# Tool Selection

Use this reference when choosing analyzers or explaining tradeoffs.

## Preferred order

1. `cppcheck`
2. `clang-tidy`
3. `clang --analyze`
4. project-specific or commercial analyzers already present in the environment

## `cppcheck`

Choose `cppcheck` when:

- the repository is mostly C or C++
- a quick first pass is needed
- compile metadata is incomplete
- the environment is simple and portability matters

Strengths:

- easy to adopt
- useful baseline coverage for embedded C projects
- reasonably good signal for memory, bounds, uninitialized data, and common logic issues

Weaknesses:

- limited semantic depth compared with build-aware Clang flows
- may over-report around macros, target-specific extensions, and register idioms

## `clang-tidy`

Choose `clang-tidy` when:

- `compile_commands.json` exists or can be generated reliably
- the code uses modern C++ or complex preprocessor configuration
- parse fidelity matters

Strengths:

- better compiler-aware parsing
- stronger type and language-aware checks
- good fit when compile database quality is high

Weaknesses:

- quickly degrades when compile flags are incomplete
- can become noisy with vendor extensions and missing headers

## `clang --analyze`

Use as a supplement when:

- you want path-sensitive checks
- suspicious control-flow or resource-handling issues need deeper inspection

Do not use it as the only reporting basis unless it is the best available option.

## Commercial or project-specific analyzers

If tools such as PC-lint, Coverity, Klocwork, QAC, or internal wrappers are already present, prefer using them as first-class inputs rather than ignoring them.

When combining outputs from multiple analyzers:

- preserve tool origin
- normalize categories and priorities
- de-duplicate obvious duplicates carefully

## No build database case

If no reliable build metadata exists:

- try to infer macros, include paths, and standards from build files
- warn that confidence is reduced
- avoid overstating rule coverage
- prefer analyzers that tolerate partial configuration
