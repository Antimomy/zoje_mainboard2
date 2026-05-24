"""
Parse an Altium Designer Smart PDF schematic export to JSON + TXT.
Usage: python parse_pdf.py <pdf_path> [--output-dir <dir>]

Extracts:
  - All components with designator, pins, and comment (value/part number)
  - All nets with connected pins
  - Pin-to-net mapping
Outputs: <output-dir>/schematic_data.json, <output-dir>/schematic_data.txt
"""

import argparse
import json
import re
import sys
from collections import defaultdict
from pathlib import Path

import PyPDF2


# ---------------------------------------------------------------------------
#  Bookmark / outline parsing  (100% accurate structural data)
# ---------------------------------------------------------------------------

def parse_outline_tree(outline):
    """Walk the PyPDF2 outline tree into a flat list of parent→child entries."""
    results = []

    def walk(items, depth=0, parents=None):
        if parents is None:
            parents = []
        for item in items:
            if isinstance(item, list):
                walk(item, depth + 1, parents)
            else:
                title = item.title.strip() if hasattr(item, 'title') else str(item)
                results.append({
                    "depth": depth,
                    "title": title,
                    "parents": list(parents),
                })
                walk([], depth + 1, parents + [title])

    walk(outline)
    return results


def extract_bookmark_data(outline):
    """Extract components and nets from the PDF outline/bookmark tree."""
    entries = parse_outline_tree(outline)
    components = {}
    nets = {}
    current_component = None
    current_net = None
    in_pins = False
    in_components = False
    in_nets = False

    for entry in entries:
        depth = entry["depth"]
        title = entry["title"]

        if depth == 2 and title == "Components":
            in_components, in_nets = True, False; continue
        if depth == 2 and title == "Nets":
            in_components, in_nets = False, True; continue

        if in_components:
            if depth == 3:
                current_component = title
                components[title] = {"pins": []}
            elif depth == 4 and current_component:
                components[current_component]["pins"].append(title)

        if in_nets:
            if depth == 3:
                current_net = title
                nets[title] = {"pins": []}
                in_pins = False
            elif depth == 4:
                in_pins = (title == "Pins")
            elif depth == 5 and in_pins and current_net:
                nets[current_net]["pins"].append(title)

    return components, nets


# ---------------------------------------------------------------------------
#  Comment extraction from raw text  (heuristic, best-effort)
# ---------------------------------------------------------------------------

KNOWN_DESIG_PREFIXES = {'R','C','CE','D','ESD','J','K','L','P','Q','RT','S','T','U','Y','S1'}


def _is_in_pi_area(raw_text, pos):
    """True if position is inside a PIxxx/COxxx/NLxxx Altium internal token."""
    token_start = pos
    while token_start > 0 and raw_text[token_start - 1] not in (' ', '\n', '\t', '\r'):
        token_start -= 1
    token = raw_text[token_start:pos + 20]

    if token.startswith('PI') and len(token) > 4:
        if re.match(r'^PI[A-Z]{1,3}\d{2,}', token):
            return True
    if token.startswith('CO') and len(token) > 4:
        m = re.match(r'^CO([A-Z]{1,3})\d+', token)
        if m and m.group(1) in KNOWN_DESIG_PREFIXES:
            return True
    if token.startswith('NL') and len(token) > 4:
        if re.match(r'^NL[A-Z0-9_]+', token):
            return True
    return False


def _is_valid_comment(comment):
    """Reject internal identifiers, pin names, net labels, etc."""
    if not comment or len(comment) < 2:
        return False
    if re.match(r'^PI[A-Z]+\d+$', comment) or re.match(r'^CO[A-Z]+\d+$', comment):
        return False
    if re.match(r'^NL[A-Z0-9_]+$', comment) and '_' in comment:
        return False
    if re.match(r'^\d+$', comment):
        return False
    if comment.startswith('/') or comment.startswith('_'):
        return False
    if re.match(r'^P[A-F]\d+', comment) and len(comment) <= 12:
        return False
    if re.match(r'^[A-Z][A-Z0-9_]+$', comment) and '_' in comment and '/' not in comment:
        return False
    return True


def _trim_trailing_desig(comment):
    """Remove a merged designator suffix, e.g. 'MMBT3904R23' -> 'MMBT3904'."""
    m = re.search(r'([RCDQLPJUYKT]+\d{1,4})$', comment)
    if m:
        suffix = m.group(1)
        remaining = comment[:m.start()].strip()
        if len(remaining) >= 3 and len(suffix) <= 5:
            return remaining
    return comment


def _extract_comment(desig, after_text):
    """Extract the component comment from text following the designator."""
    after_text = after_text.strip()
    if not after_text:
        return ""

    # U-type ICs
    if desig.startswith('U'):
        lines = after_text.split('\n')
        for line in lines[:3]:
            line = line.strip()
            if not line:
                continue
            m = re.match(r'IC-[\w\s\-]+', line)
            if m:
                comment = re.sub(r'(?<=[A-Z])([A-Z]{1,2}\d{1,3})$', '', m.group(0).strip()).strip()
                if _is_valid_comment(comment):
                    return comment
            part_match = re.match(r'([A-Z][A-Z0-9\-]+)', line)
            if part_match and len(part_match.group(1)) >= 4:
                comment = part_match.group(1)
                if _is_valid_comment(comment):
                    return comment
        for line in lines[:3]:
            line = line.strip()
            if line and len(line) > 1 and not line[0].isdigit() and _is_valid_comment(line):
                return line
        return ""

    # Value patterns for R, C, L, D, etc.
    value_patterns = [
        re.compile(r'^IC-[\w\-]+'),
        re.compile(r'^[\d.]+[kKmM]?[Rr]?\d*\s*/\s*\d+[.%]\d*\s*/\s*\w+'),
        re.compile(r'^[\d.]+[numkp][Ff]\s*/\s*[\d.]+\s*[Vv]\s*(/\s*\w+)?'),
        re.compile(r'^[\d.]+[numkp]?[Hh]\s*/\s*[\d.]+\s*[Aa]'),
        re.compile(r'^[A-Z][A-Z0-9]+[\-\s]\d+[A-Za-z]*M'),
        re.compile(r'^[\d.]+\s*[kKM]?Hz'),
        re.compile(r'^[A-Z][A-Z0-9]+\d*[A-Za-z]?'),
        re.compile(r'^Header\s+\d+'),
        re.compile(r'^IPEX'),
        re.compile(r'^[a-z]+[\-A-Z]+\d+[\-A-Za-z0-9]+'),
        re.compile(r'^[A-Z0-9]{5,}[A-Z][0-9]+'),
        re.compile(r'^[A-Z][A-Z0-9]+[\-\s][\w\-]+'),
        re.compile(r'^[A-Z][A-Z0-9]+[\-\s]?\w*'),
    ]

    lines = after_text.split('\n')
    candidates = [l.strip() for l in lines[:2] if l.strip() and len(l.strip()) > 1]

    for candidate in candidates:
        candidate = re.sub(r'\s*GND\s*$', '', candidate).strip()
        candidate = re.sub(r'\s+[A-Z]+\d+$', '', candidate).strip()
        for pat in value_patterns:
            m = pat.match(candidate)
            if m:
                comment = _trim_trailing_desig(m.group(0).strip())
                if _is_valid_comment(comment):
                    return comment

    # Non-R/C fallback
    if not re.match(r'^[RC]', desig):
        for candidate in candidates:
            if _is_valid_comment(candidate):
                return re.sub(r'\s*GND.*$', '', candidate).strip()

    return ""


def _looks_like_pin_definition(comment):
    return '/' in comment and comment.count('/') >= 3 and len(comment) > 40


def find_comments_from_text(components, raw_text):
    """Match every known designator to its comment in the raw PDF text."""
    sorted_desigs = sorted(components.keys(), key=len, reverse=True)
    desig_re = re.compile('|'.join(re.escape(d) for d in sorted_desigs))
    candidates = {d: [] for d in components}

    # Standalone matches
    for match in desig_re.finditer(raw_text):
        desig = match.group(0)
        if desig not in components or _is_in_pi_area(raw_text, match.start()):
            continue
        comment = _extract_comment(desig, raw_text[match.end():match.end() + 200])
        if comment and not _looks_like_pin_definition(comment):
            candidates[desig].append(comment)

    # Merged matches (designator+comment on same line, e.g. "CE1100uF/...")
    for desig in components:
        if candidates[desig]:
            continue
        merged_re = re.compile(re.escape(desig) + r'(?=[A-Z0-9./])')
        for match in merged_re.finditer(raw_text):
            if _is_in_pi_area(raw_text, match.start()):
                continue
            comment = _extract_comment(desig, raw_text[match.start() + len(desig):match.start() + len(desig) + 150])
            if comment and not _looks_like_pin_definition(comment):
                candidates[desig].append(comment)

    return {d: cs[0] for d, cs in candidates.items() if cs}


# ---------------------------------------------------------------------------
#  Output builders
# ---------------------------------------------------------------------------

def build_output(components, nets, comments):
    """Build the final structured output dict."""

    def _sort_key(name):
        m = re.match(r'^([A-Z]+)(\d+)$', name)
        return (m.group(1), int(m.group(2))) if m else (name, 0)

    sorted_comps = sorted(components.keys(), key=_sort_key)

    comps_out = {}
    for desig in sorted_comps:
        data = components[desig]
        comment = comments.get(desig, "")
        pnums = [int(re.search(r'\d+$', p).group()) for p in data["pins"]]
        comps_out[desig] = {
            "pins": [p for _, p in sorted(zip(pnums, data["pins"]))],
            "comment": comment,
            "type": "R/C" if re.match(r'^[RC]', desig) else "IC/Module" if desig.startswith('U') else "Other",
        }

    nets_out = {}
    for name in sorted(nets.keys()):
        nets_out[name] = {"pins": sorted(nets[name]["pins"])}

    r_cnt = sum(1 for d in components if d.startswith("R"))
    c_cnt = sum(1 for d in components if d.startswith("C"))
    u_cnt = sum(1 for d in components if d.startswith("U"))

    return {
        "metadata": {
            "total_components": len(components),
            "total_nets": len(nets),
            "r_count": r_cnt, "c_count": c_cnt, "u_count": u_cnt,
        },
        "components": comps_out,
        "nets": nets_out,
    }


def write_json(output, path):
    with open(path, "w", encoding="utf-8") as f:
        json.dump(output, f, ensure_ascii=False, indent=2)


def write_txt(output, path):
    """Write a human/LLM-readable text file with 4 logical sections."""
    L = []
    W = "=" * 72
    meta = output["metadata"]

    L += [W, "  Schematic Parse Results", W, "",
          f"  Total Components: {meta['total_components']}  (R: {meta['r_count']}, C: {meta['c_count']}, U: {meta['u_count']})",
          f"  Total Nets:      {meta['total_nets']}", ""]

    # Section 1 — Component table
    L += [W, "  Section 1 — Component List", W, ""]
    L += [f"  {'Desig':<8} {'Type':<12} {'Pins':<6} {'Comment':<48}"]
    L += [f"  {'-'*8} {'-'*12} {'-'*6} {'-'*48}"]
    for desig, data in output["components"].items():
        L.append(f"  {desig:<8} {data['type']:<12} {len(data['pins']):<6} {data['comment']:<48}")

    # Section 2 — Component pins
    L += ["", W, "  Section 2 — Component Pin Details", W]
    for desig, data in output["components"].items():
        tag = f"  [{data['comment']}]" if data['comment'] else ""
        L.append(f"\n  {desig} {tag}")
        L.append(f"    Pins ({len(data['pins'])}): {', '.join(data['pins'])}")

    # Section 3 — Nets
    L += ["", "", W, "  Section 3 — Net Connections", W]
    for name, data in output["nets"].items():
        L.append(f"\n  [{name}]  ({len(data['pins'])} pins)")
        L.append(f"    {', '.join(data['pins'])}")

    # Section 4 — Pin-to-Net map
    L += ["", "", W, "  Section 4 — Pin-to-Net Map", W, ""]
    pin_to_nets = defaultdict(list)
    for name, data in output["nets"].items():
        for pin in data["pins"]:
            pin_to_nets[pin].append(name)

    def _pin_key(pin):
        m = re.match(r'^([A-Z]+)(\d+)-(\d+)$', pin)
        return (m.group(1), int(m.group(2)), int(m.group(3))) if m else (pin, 0, 0)

    for pin in sorted(pin_to_nets, key=_pin_key):
        nets = pin_to_nets[pin]
        L.append(f"  {pin:<12} -> {nets[0]}" if len(nets) == 1
                 else f"  {pin:<12} -> {', '.join(nets)}  *** MULTIPLE NETS!")

    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(L))


# ---------------------------------------------------------------------------
#  Main
# ---------------------------------------------------------------------------

def main():
    parser = argparse.ArgumentParser(
        description="Parse Altium Designer Smart PDF schematic to structured data.")
    parser.add_argument("pdf", type=Path, help="Path to the schematic PDF")
    parser.add_argument("--output-dir", "-o", type=Path, default=Path("output"),
                        help="Output directory (default: ./output/)")
    args = parser.parse_args()

    pdf_path = args.pdf.resolve()
    if not pdf_path.exists():
        print(f"ERROR: PDF not found: {pdf_path}", file=sys.stderr)
        sys.exit(1)

    out_dir = args.output_dir.resolve()
    out_dir.mkdir(parents=True, exist_ok=True)

    print(f"Reading: {pdf_path}")

    # Step 1 — bookmarks
    reader = PyPDF2.PdfReader(str(pdf_path))
    components, nets = extract_bookmark_data(reader.outline)
    print(f"  Components: {len(components)}")
    print(f"  Nets:       {len(nets)}")

    # Step 2 — comment extraction
    raw_text = reader.pages[0].extract_text()
    comments = find_comments_from_text(components, raw_text)
    matched = len(comments)
    print(f"  Comments matched: {matched}/{len(components)}")

    # Step 3 — output
    output = build_output(components, nets, comments)

    json_path = out_dir / "schematic_data.json"
    txt_path = out_dir / "schematic_data.txt"
    write_json(output, json_path)
    write_txt(output, txt_path)

    print(f"\nWritten:")
    print(f"  {json_path}")
    print(f"  {txt_path}")


if __name__ == "__main__":
    main()
