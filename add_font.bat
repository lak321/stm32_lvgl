@echo off
cd /d "%~dp0"
powershell -ExecutionPolicy Bypass -Command "$c=[System.IO.File]::ReadAllText('USER\LCD.uvprojx');$t='lv_montserrat_16.c</FilePath>'+[char]10+'            </File>'+[char]10+'            <File>'+[char]10+'              <FileName>lv_anim.c</FileName>';$i='lv_montserrat_16.c</FilePath>'+[char]10+'            </File>'+[char]10+'            <File>'+[char]10+'              <FileName>my_font_chinese.c</FileName>'+[char]10+'              <FileType>1</FileType>'+[char]10+'              <FilePath>..\LVGL\src\font\my_font_chinese.c</FilePath>'+[char]10+'            </File>'+[char]10+'            <File>'+[char]10+'              <FileName>lv_anim.c</FileName>';$c=$c.Replace($t,$i);[System.IO.File]::WriteAllText('USER\LCD.uvprojx',$c);Write-Host 'OK'"
pause
