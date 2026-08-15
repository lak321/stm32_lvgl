# build.ps1 - STM32F103ZET6 + 1.8 LCD (Hardware SPI + DMA)
# PowerShell build script

$TOOLCHAIN = "C:/Tools/ARM_GCC/bin/arm-none-eabi-"
$CC = "${TOOLCHAIN}gcc"
$OBJCOPY = "${TOOLCHAIN}objcopy"
$SIZE = "${TOOLCHAIN}size"

$TARGET = "1.8LCD_SPI_DMA"
# 用独立目录 OBJ_GCC, 避免与 Keil (OBJ/) 共用目录互相覆盖对象文件
# (GCC ELF .o 会破坏 Keil ARMCC 增量链接, 反之亦然)
$BUILD_DIR = "OBJ_GCC"
$MCU = "-mcpu=cortex-m3"
$MTHUMB = "-mthumb"
$SPECS_NANO = "-specs=nano.specs"
$SPECS_NOSYS = "-specs=nosys.specs"
$DEFS = @("-DUSE_STDPERIPH_DRIVER", "-DSTM32F10X_HD", "-DLV_CONF_INCLUDE_SIMPLE")
$INCLUDES = @(
    "-ICORE", "-ISTM32F10x_FWLib/inc", "-IUSER",
    "-ISYSTEM/delay", "-ISYSTEM/sys", "-ISYSTEM/usart",
    "-IHARDWARE/LED", "-IHARDWARE/LCD", "-IHARDWARE/SPI",
    "-IHARDWARE/DMA", "-IHARDWARE/TOUCH", "-IHARDWARE/GUI",
    "-IHARDWARE/PH_SENSOR",
    "-IHARDWARE/KEY",
    "-IHARDWARE/RTC",
    "-ILVGL",
    "-IFreeRTOS/include", "-IFreeRTOS/portable/GCC/ARM_CM3"
)
$COPTS = @("-Os", "-ffunction-sections", "-fdata-sections", "-std=c99", "-g")
$CFLAGS = @($MCU, $MTHUMB) + $DEFS + $INCLUDES + $COPTS
$LDFLAGS = @($MCU, $MTHUMB, $SPECS_NANO, $SPECS_NOSYS, "-nostartfiles", "-Tstm32f103ze.ld", "-Wl,--gc-sections", "-Wl,-Map=$BUILD_DIR/$TARGET.map", "-g")

New-Item -ItemType Directory -Force -Path $BUILD_DIR | Out-Null

$SRCS = @(
    "CORE/core_cm3.c",
    "CORE/startup_stm32f10x_hd_gcc.s",
    # FreeRTOS kernel
    "FreeRTOS/croutine.c",
    "FreeRTOS/event_groups.c",
    "FreeRTOS/list.c",
    "FreeRTOS/queue.c",
    "FreeRTOS/tasks.c",
    "FreeRTOS/timers.c",
    "FreeRTOS/portable/GCC/ARM_CM3/port.c",
    "FreeRTOS/portable/MemMang/heap_4.c",
    "SYSTEM/delay/delay.c",
    "SYSTEM/sys/sys.c",
    "SYSTEM/usart/usart.c",
    "HARDWARE/LED/led.c",
    "HARDWARE/LCD/lcd.c",
    "HARDWARE/LCD/lcd_init.c",
    "HARDWARE/SPI/spi.c",
    "HARDWARE/DMA/dma.c",
    "HARDWARE/TOUCH/touch.c",
    "HARDWARE/KEY/key.c",
    "HARDWARE/PH_SENSOR/ph_sensor.c",
    "HARDWARE/RTC/rtc.c",
    "HARDWARE/GUI/GUI_App.c",
    "STM32F10x_FWLib/src/misc.c",
    "STM32F10x_FWLib/src/stm32f10x_bkp.c",
    "STM32F10x_FWLib/src/stm32f10x_dbgmcu.c",
    "STM32F10x_FWLib/src/stm32f10x_dma.c",
    "STM32F10x_FWLib/src/stm32f10x_gpio.c",
    "STM32F10x_FWLib/src/stm32f10x_pwr.c",
    "STM32F10x_FWLib/src/stm32f10x_rcc.c",
    "STM32F10x_FWLib/src/stm32f10x_rtc.c",
    "STM32F10x_FWLib/src/stm32f10x_spi.c",
    "STM32F10x_FWLib/src/stm32f10x_tim.c",
    "STM32F10x_FWLib/src/stm32f10x_usart.c",
    "USER/main.c",
    "USER/stm32f10x_it.c",
    "USER/system_stm32f10x.c",
    "LVGL/lv_port_disp.c",
    "LVGL/lv_port_indev.c",
    # LVGL core
    "LVGL/src/core/lv_disp.c",
    "LVGL/src/core/lv_event.c",
    "LVGL/src/core/lv_group.c",
    "LVGL/src/core/lv_indev.c",
    "LVGL/src/core/lv_indev_scroll.c",
    "LVGL/src/core/lv_obj.c",
    "LVGL/src/core/lv_obj_class.c",
    "LVGL/src/core/lv_obj_draw.c",
    "LVGL/src/core/lv_obj_pos.c",
    "LVGL/src/core/lv_obj_scroll.c",
    "LVGL/src/core/lv_obj_style.c",
    "LVGL/src/core/lv_obj_style_gen.c",
    "LVGL/src/core/lv_obj_tree.c",
    "LVGL/src/core/lv_refr.c",
    "LVGL/src/core/lv_theme.c",
    # LVGL draw
    "LVGL/src/draw/lv_draw.c",
    "LVGL/src/draw/lv_draw_arc.c",
    "LVGL/src/draw/lv_draw_img.c",
    "LVGL/src/draw/lv_draw_label.c",
    "LVGL/src/draw/lv_draw_line.c",
    "LVGL/src/draw/lv_draw_mask.c",
    "LVGL/src/draw/lv_draw_rect.c",
    "LVGL/src/draw/lv_draw_transform.c",
    "LVGL/src/draw/lv_draw_layer.c",
    "LVGL/src/draw/lv_draw_triangle.c",
    "LVGL/src/draw/lv_img_buf.c",
    "LVGL/src/draw/lv_img_cache.c",
    "LVGL/src/draw/lv_img_decoder.c",
    # LVGL draw/sw (software render)
    "LVGL/src/draw/sw/lv_draw_sw.c",
    "LVGL/src/draw/sw/lv_draw_sw_arc.c",
    "LVGL/src/draw/sw/lv_draw_sw_blend.c",
    "LVGL/src/draw/sw/lv_draw_sw_dither.c",
    "LVGL/src/draw/sw/lv_draw_sw_gradient.c",
    "LVGL/src/draw/sw/lv_draw_sw_img.c",
    "LVGL/src/draw/sw/lv_draw_sw_layer.c",
    "LVGL/src/draw/sw/lv_draw_sw_letter.c",
    "LVGL/src/draw/sw/lv_draw_sw_line.c",
    "LVGL/src/draw/sw/lv_draw_sw_polygon.c",
    "LVGL/src/draw/sw/lv_draw_sw_rect.c",
    "LVGL/src/draw/sw/lv_draw_sw_transform.c",
    # LVGL font
    "LVGL/src/font/lv_font.c",
    "LVGL/src/font/lv_font_fmt_txt.c",
    "LVGL/src/font/lv_font_montserrat_8.c",
    "LVGL/src/font/lv_font_montserrat_10.c",
    "LVGL/src/font/lv_font_montserrat_12.c",
    "LVGL/src/font/lv_font_montserrat_14.c",
    "LVGL/src/font/lv_font_montserrat_16.c",
    "LVGL/src/font/my_font_chinese.c",
    "LVGL/src/font/lv_icons.c",
    "LVGL/src/font/lv_dolphin.c",
    # LVGL hal
    "LVGL/src/hal/lv_hal_disp.c",
    "LVGL/src/hal/lv_hal_indev.c",
    "LVGL/src/hal/lv_hal_tick.c",
    # LVGL misc
    "LVGL/src/misc/lv_anim.c",
    "LVGL/src/misc/lv_anim_timeline.c",
    "LVGL/src/misc/lv_area.c",
    "LVGL/src/misc/lv_async.c",
    "LVGL/src/misc/lv_bidi.c",
    "LVGL/src/misc/lv_color.c",
    "LVGL/src/misc/lv_fs.c",
    "LVGL/src/misc/lv_gc.c",
    "LVGL/src/misc/lv_ll.c",
    "LVGL/src/misc/lv_log.c",
    "LVGL/src/misc/lv_lru.c",
    "LVGL/src/misc/lv_math.c",
    "LVGL/src/misc/lv_mem.c",
    "LVGL/src/misc/lv_printf.c",
    "LVGL/src/misc/lv_style.c",
    "LVGL/src/misc/lv_style_gen.c",
    "LVGL/src/misc/lv_timer.c",
    "LVGL/src/misc/lv_tlsf.c",
    "LVGL/src/misc/lv_txt.c",
    "LVGL/src/misc/lv_txt_ap.c",
    # lv_types.c is a header-only file in v8.3 (no .c)
    "LVGL/src/misc/lv_utils.c",
    # LVGL widgets
    "LVGL/src/widgets/lv_arc.c",
    "LVGL/src/widgets/lv_bar.c",
    "LVGL/src/widgets/lv_btn.c",
    "LVGL/src/widgets/lv_btnmatrix.c",
    "LVGL/src/widgets/lv_canvas.c",
    "LVGL/src/widgets/lv_checkbox.c",
    "LVGL/src/widgets/lv_dropdown.c",
    "LVGL/src/widgets/lv_img.c",
    "LVGL/src/widgets/lv_label.c",
    "LVGL/src/widgets/lv_line.c",
    "LVGL/src/widgets/lv_roller.c",
    "LVGL/src/widgets/lv_slider.c",
    "LVGL/src/widgets/lv_switch.c",
    "LVGL/src/widgets/lv_table.c",
    "LVGL/src/widgets/lv_textarea.c",
    "LVGL/src/widgets/lv_objx_templ.c",
    # LVGL extra - core
    "LVGL/src/extra/lv_extra.c",
    # LVGL extra - widgets
    "LVGL/src/extra/layouts/flex/lv_flex.c",
    "LVGL/src/extra/layouts/grid/lv_grid.c",
    "LVGL/src/extra/themes/default/lv_theme_default.c",
    "LVGL/src/extra/themes/basic/lv_theme_basic.c",
    "LVGL/src/extra/themes/mono/lv_theme_mono.c",
    "LVGL/src/extra/widgets/tabview/lv_tabview.c",
    "LVGL/src/extra/widgets/list/lv_list.c",
    "LVGL/src/extra/widgets/imgbtn/lv_imgbtn.c",
    "LVGL/src/extra/widgets/msgbox/lv_msgbox.c",
    "LVGL/src/extra/widgets/tileview/lv_tileview.c",
    "LVGL/src/extra/widgets/colorwheel/lv_colorwheel.c",
    "LVGL/src/extra/others/snapshot/lv_snapshot.c"
)

$OBJS = @()

foreach ($src in $SRCS) {
    $srcItem = Get-Item $src
    $objName = $srcItem.BaseName + ".o"
    $obj = Join-Path $BUILD_DIR $objName
    $OBJS += $obj
    if ($src.EndsWith(".s")) {
        Write-Host "AS $src"
        & $CC @CFLAGS "-x" "assembler-with-cpp" "-c" $src "-o" $obj
    } else {
        Write-Host "CC $src"
        & $CC @CFLAGS "-c" $src "-o" $obj
    }
    if ($LASTEXITCODE -ne 0) {
        Write-Error "FAIL: $src"
        exit 1
    }
}

Write-Host "LD $BUILD_DIR/$TARGET.elf"
& $CC @LDFLAGS @OBJS "-lm" "-o" "$BUILD_DIR/$TARGET.elf"
if ($LASTEXITCODE -ne 0) {
    Write-Error "LINK FAIL"
    exit 1
}

& $SIZE "$BUILD_DIR/$TARGET.elf"
& $OBJCOPY "-O" "ihex" "$BUILD_DIR/$TARGET.elf" "$BUILD_DIR/$TARGET.hex"
& $OBJCOPY "-O" "binary" "$BUILD_DIR/$TARGET.elf" "$BUILD_DIR/$TARGET.bin"
Write-Host "DONE: $BUILD_DIR/$TARGET.hex"



