$proj = "C:\Users\35391\Desktop\鱼缸控制器\04-1.8LCD显示屏STM32F103ZET6_硬件SPI+DMA\USER\LCD.uvprojx"
$content = [System.IO.File]::ReadAllText($proj)

$target = '<FilePath>..\LVGL\src\font\lv_font_montserrat_16.c</FilePath>
            </File>
            <File>
              <FileName>lv_anim.c</FileName>'

$insert = '<FilePath>..\LVGL\src\font\lv_font_montserrat_16.c</FilePath>
            </File>
            <File>
              <FileName>my_font_chinese.c</FileName>
              <FileType>1</FileType>
              <FilePath>..\LVGL\src\font\my_font_chinese.c</FilePath>
            </File>
            <File>
              <FileName>lv_anim.c</FileName>'

if ($content.Contains($target)) {
    $content = $content.Replace($target, $insert)
    [System.IO.File]::WriteAllText($proj, $content)
    Write-Host "OK: my_font_chinese.c added"
} else {
    Write-Host "FAIL: pattern not found"
    $idx = $content.IndexOf("lv_font_montserrat_16.c</FilePath>")
    if ($idx -ge 0) {
        Write-Host "Context: " $content.Substring($idx, 120)
    }
}
