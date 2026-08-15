$proj = "C:\Users\35391\Desktop\鱼缸控制器\04-1.8LCD显示屏STM32F103ZET6_硬件SPI+DMA\USER\LCD.uvprojx"
$data = [System.IO.File]::ReadAllText($proj)

# Fix the form-feed corrupted path
$data = $data.Replace("..\LVGL\src" + [char]0x0C + "ont\my_font_chinese.c", "..\LVGL\src\font\my_font_chinese.c")
$data = $data.Replace("..\LVGL\src\ont\my_font_chinese.c", "..\LVGL\src\font\my_font_chinese.c")

# Remove duplicate entries - keep only the LAST occurrence
$idx = $data.LastIndexOf("<FileName>my_font_chinese.c</FileName>")
if ($idx -gt 0) {
    # Remove the first occurrence's full <File> block
    $first = $data.IndexOf("<FileName>my_font_chinese.c</FileName>")
    if ($first -ne $idx) {
        $blockStart = $data.LastIndexOf("<File>`n", $first)
        if ($blockStart -eq -1) { $blockStart = $data.LastIndexOf("<File>`r`n", $first) }
        $blockEnd = $data.IndexOf("</File>", $first) + 7
        $data = $data.Substring(0, $blockStart) + $data.Substring($blockEnd)
    }
}

[System.IO.File]::WriteAllText($proj, $data)
Write-Host "OK"

# Verify
$count = [regex]::Matches($data, "my_font_chinese.c").Count
Write-Host "Count: $count"
