# copy_font_data.ps1
# 从 lv_font_conv 生成的源文件中提取 0-9 + A-Z 位图数据，写入 my_font_16.c
# 源文件: C:\Users\22759\my_font_16.c (Arial, 4bpp, --no-compress, --no-compare)
# 提取范围: U+0030 '0' ~ U+005A 'Z'，共 36 个字符

$srcFile = "C:\Users\22759\my_font_16.c"
$dstFile = "D:\thingcom\jizhenbao\MainBoard0529\MainBoard\Workspace\CB2\Drivers\font\my_font_16.c"

if (-not (Test-Path $srcFile)) {
    Write-Error "源文件不存在: $srcFile"
    exit 1
}

# 读取源文件全部行
$srcLines = Get-Content $srcFile

# 找 glyph_bitmap[] 声明的起始行
$startIdx = -1
$endIdx = -1
for ($i = 0; $i -lt $srcLines.Count; $i++) {
    if ($srcLines[$i] -match 'const uint8_t glyph_bitmap\[\]') {
        $startIdx = $i
    }
    if ($startIdx -ge 0 -and $srcLines[$i] -match 'U\+005A "Z"') {
        # 找到 Z 标记后，继续找到数组结束 };
        for ($j = $i; $j -lt $srcLines.Count; $j++) {
            if ($srcLines[$j] -match '^\s*\}\s*;\s*$') {
                $endIdx = $j
                break
            }
        }
        break
    }
}

if ($startIdx -lt 0) {
    Write-Error "未找到 glyph_bitmap[] 声明"
    exit 1
}
if ($endIdx -lt 0) {
    # 如果没有找到 Z 的标记，说明字符可能一直到数组结束
    # 找 }; 作为结束
    for ($i = $startIdx + 1; $i -lt $srcLines.Count; $i++) {
        if ($srcLines[$i] -match '^\s*\}\s*;\s*$' -and ($i -gt $startIdx + 10)) {
            # 确认这是数组的 } 不是其他结构的
            # 检查前几行是否还有数据
            $endIdx = $i
            break
        }
    }
}

Write-Host "源文件行数: $($srcLines.Count)"
Write-Host "位图数组起始行: $startIdx (内容: $($srcLines[$startIdx]))"
Write-Host "位图数组结束行: $endIdx (内容: $($srcLines[$endIdx]))"

# 提取位图数据行（从起始行到结束行）
$bitmapLines = $srcLines[$startIdx..$endIdx]

Write-Host "提取位图数据: $($bitmapLines.Count) 行"

# 读取目标文件
$dstLines = Get-Content $dstFile

# 找目标文件中 /* U+0030 "0" */ 之前的位置
$insertStart = -1
$insertEnd = -1
for ($i = 0; $i -lt $dstLines.Count; $i++) {
    if ($dstLines[$i] -match 'const uint8_t glyph_bitmap\[\]') {
        $insertStart = $i
    }
    if ($insertStart -ge 0 -and $dstLines[$i] -match '^\s*\}\s*;\s*$') {
        $insertEnd = $i
        break
    }
}

if ($insertStart -lt 0 -or $insertEnd -lt 0) {
    Write-Error "目标文件中未找到 bitmap 数组边界"
    exit 1
}

Write-Host "目标文件数组起始行: $insertStart"
Write-Host "目标文件数组结束行: $insertEnd"

# 构建新的目标文件内容
# 保留数组声明行之前的全部内容
$newContent = @()
# 添加数组声明前的所有行
for ($i = 0; $i -lt $insertStart; $i++) {
    $newContent += $dstLines[$i]
}
# 添加新的数组声明（使用源文件中的声明，但移除 static LV_ATTRIBUTE_LARGE_CONST）
$bitmapLines[0] = $bitmapLines[0] -replace 'static\s+LV_ATTRIBUTE_LARGE_CONST\s+', ''
$newContent += $bitmapLines[0]
# 添加数字 0-9 的位图数据（源文件中去掉了第一行声明和最后一行 };）
for ($i = 1; $i -lt ($bitmapLines.Count - 1); $i++) {
    $newContent += $bitmapLines[$i]
}
# 添加数组结束 }
$newContent += $bitmapLines[$bitmapLines.Count - 1]
# 添加目标文件中数组 } 之后的全部内容
for ($i = $insertEnd + 1; $i -lt $dstLines.Count; $i++) {
    $newContent += $dstLines[$i]
}

# 写入目标文件
$newContent | Set-Content $dstFile -Encoding UTF8

Write-Host "完成! 目标文件已更新: $dstFile"
Write-Host "写入 $($bitmapLines.Count - 2) 行位图数据 (不含声明和结束)"
Write-Host ""
Write-Host "验证:"
# 检查新文件中的 font_glyphs 描述符是否被正确保留
$verifyLines = Get-Content $dstFile
$glyphFound = $false
for ($i = 0; $i -lt $verifyLines.Count; $i++) {
    if ($verifyLines[$i] -match 'font_glyphs') {
        $glyphFound = $true
    }
}
if ($glyphFound) {
    Write-Host "[OK] font_glyphs 描述符保留"
} else {
    Write-Warn "[WARN] font_glyphs 描述符可能丢失!"
}
Write-Host "新文件总行数: $($verifyLines.Count)"
