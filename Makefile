# Makefile for STM32F103ZET6 + 1.8 LCD (Hardware SPI + DMA)
# ARM GCC toolchain
# 源文件列表与 build.ps1 保持一致

TOOLCHAIN := /c/Tools/ARM_GCC/bin/arm-none-eabi-
CC    := $(TOOLCHAIN)gcc
AS    := $(TOOLCHAIN)gcc -x assembler-with-cpp
OBJCOPY := $(TOOLCHAIN)objcopy
SIZE  := $(TOOLCHAIN)size

TARGET := 1.8LCD_SPI_DMA

# MCU settings
MCU := -mcpu=cortex-m3 -mthumb
FPU :=
SPECS := -specs=nano.specs -specs=nosys.specs

# Defines
DEFS := -DUSE_STDPERIPH_DRIVER -DSTM32F10X_HD -DLV_CONF_INCLUDE_SIMPLE

# Include paths
INCLUDES := \
	-ICORE \
	-ISTM32F10x_FWLib/inc \
	-IUSER \
	-ISYSTEM/delay \
	-ISYSTEM/sys \
	-ISYSTEM/usart \
	-IHARDWARE/LED \
	-IHARDWARE/LCD \
	-IHARDWARE/SPI \
	-IHARDWARE/DMA \
	-IHARDWARE/TOUCH \
	-IHARDWARE/PH_SENSOR \
	-IHARDWARE/KEY \
	-IHARDWARE/RTC \
	-IHARDWARE/GUI \
	-ILVGL \
	-IFreeRTOS/include \
	-IFreeRTOS/portable/GCC/ARM_CM3

# Compiler flags
CFLAGS := $(MCU) $(FPU) $(DEFS) $(INCLUDES)
CFLAGS += -Wall -Wextra -Os -ffunction-sections -fdata-sections
CFLAGS += -std=c99 -g

# Linker flags
LDFLAGS := $(MCU) $(FPU) $(SPECS)
LDFLAGS += -Tstm32f103ze.ld -Wl,--gc-sections -Wl,-Map=$(TARGET).map -g

# Source files - CORE
SRCS_CORE := \
	CORE/core_cm3.c

SRCS_ASM := \
	CORE/startup_stm32f10x_hd_gcc.s

# Source files - FreeRTOS
SRCS_FREERTOS := \
	FreeRTOS/croutine.c \
	FreeRTOS/event_groups.c \
	FreeRTOS/list.c \
	FreeRTOS/queue.c \
	FreeRTOS/tasks.c \
	FreeRTOS/timers.c \
	FreeRTOS/portable/GCC/ARM_CM3/port.c \
	FreeRTOS/portable/MemMang/heap_4.c

# Source files - SYSTEM
SRCS_SYSTEM := \
	SYSTEM/delay/delay.c \
	SYSTEM/sys/sys.c \
	SYSTEM/usart/usart.c

# Source files - HARDWARE
SRCS_HARDWARE := \
	HARDWARE/LED/led.c \
	HARDWARE/LCD/lcd.c \
	HARDWARE/LCD/lcd_init.c \
	HARDWARE/SPI/spi.c \
	HARDWARE/DMA/dma.c \
	HARDWARE/TOUCH/touch.c \
	HARDWARE/KEY/key.c \
	HARDWARE/PH_SENSOR/ph_sensor.c \
	HARDWARE/RTC/rtc.c \
	HARDWARE/GUI/GUI_App.c

# Source files - FWLib (only enabled peripherals)
SRCS_FWLIB := \
	STM32F10x_FWLib/src/misc.c \
	STM32F10x_FWLib/src/stm32f10x_bkp.c \
	STM32F10x_FWLib/src/stm32f10x_dbgmcu.c \
	STM32F10x_FWLib/src/stm32f10x_dma.c \
	STM32F10x_FWLib/src/stm32f10x_gpio.c \
	STM32F10x_FWLib/src/stm32f10x_pwr.c \
	STM32F10x_FWLib/src/stm32f10x_rcc.c \
	STM32F10x_FWLib/src/stm32f10x_rtc.c \
	STM32F10x_FWLib/src/stm32f10x_spi.c \
	STM32F10x_FWLib/src/stm32f10x_tim.c \
	STM32F10x_FWLib/src/stm32f10x_usart.c

# Source files - LVGL core
SRCS_LVGL := \
	LVGL/src/core/lv_disp.c \
	LVGL/src/core/lv_event.c \
	LVGL/src/core/lv_group.c \
	LVGL/src/core/lv_indev.c \
	LVGL/src/core/lv_indev_scroll.c \
	LVGL/src/core/lv_obj.c \
	LVGL/src/core/lv_obj_class.c \
	LVGL/src/core/lv_obj_draw.c \
	LVGL/src/core/lv_obj_pos.c \
	LVGL/src/core/lv_obj_scroll.c \
	LVGL/src/core/lv_obj_style.c \
	LVGL/src/core/lv_obj_style_gen.c \
	LVGL/src/core/lv_obj_tree.c \
	LVGL/src/core/lv_refr.c \
	LVGL/src/core/lv_theme.c

# Source files - LVGL draw
SRCS_LVGL_DRAW := \
	LVGL/src/draw/lv_draw.c \
	LVGL/src/draw/lv_draw_arc.c \
	LVGL/src/draw/lv_draw_img.c \
	LVGL/src/draw/lv_draw_label.c \
	LVGL/src/draw/lv_draw_line.c \
	LVGL/src/draw/lv_draw_mask.c \
	LVGL/src/draw/lv_draw_rect.c \
	LVGL/src/draw/lv_draw_transform.c \
	LVGL/src/draw/lv_draw_layer.c \
	LVGL/src/draw/lv_draw_triangle.c \
	LVGL/src/draw/lv_img_buf.c \
	LVGL/src/draw/lv_img_cache.c \
	LVGL/src/draw/lv_img_decoder.c \
	LVGL/src/draw/sw/lv_draw_sw.c \
	LVGL/src/draw/sw/lv_draw_sw_arc.c \
	LVGL/src/draw/sw/lv_draw_sw_blend.c \
	LVGL/src/draw/sw/lv_draw_sw_dither.c \
	LVGL/src/draw/sw/lv_draw_sw_gradient.c \
	LVGL/src/draw/sw/lv_draw_sw_img.c \
	LVGL/src/draw/sw/lv_draw_sw_layer.c \
	LVGL/src/draw/sw/lv_draw_sw_letter.c \
	LVGL/src/draw/sw/lv_draw_sw_line.c \
	LVGL/src/draw/sw/lv_draw_sw_polygon.c \
	LVGL/src/draw/sw/lv_draw_sw_rect.c \
	LVGL/src/draw/sw/lv_draw_sw_transform.c

# Source files - LVGL font
SRCS_LVGL_FONT := \
	LVGL/src/font/lv_font.c \
	LVGL/src/font/lv_font_fmt_txt.c \
	LVGL/src/font/lv_font_montserrat_8.c \
	LVGL/src/font/lv_font_montserrat_10.c \
	LVGL/src/font/lv_font_montserrat_12.c \
	LVGL/src/font/lv_font_montserrat_16.c \
	LVGL/src/font/lv_font_montserrat_14.c \
	LVGL/src/font/my_font_chinese.c \
	LVGL/src/font/lv_icons.c \
	LVGL/src/font/lv_dolphin.c

# Source files - LVGL hal
SRCS_LVGL_HAL := \
	LVGL/src/hal/lv_hal_disp.c \
	LVGL/src/hal/lv_hal_indev.c \
	LVGL/src/hal/lv_hal_tick.c

# Source files - LVGL misc
SRCS_LVGL_MISC := \
	LVGL/src/misc/lv_anim.c \
	LVGL/src/misc/lv_anim_timeline.c \
	LVGL/src/misc/lv_area.c \
	LVGL/src/misc/lv_async.c \
	LVGL/src/misc/lv_bidi.c \
	LVGL/src/misc/lv_color.c \
	LVGL/src/misc/lv_fs.c \
	LVGL/src/misc/lv_gc.c \
	LVGL/src/misc/lv_ll.c \
	LVGL/src/misc/lv_log.c \
	LVGL/src/misc/lv_lru.c \
	LVGL/src/misc/lv_math.c \
	LVGL/src/misc/lv_mem.c \
	LVGL/src/misc/lv_printf.c \
	LVGL/src/misc/lv_style.c \
	LVGL/src/misc/lv_style_gen.c \
	LVGL/src/misc/lv_timer.c \
	LVGL/src/misc/lv_tlsf.c \
	LVGL/src/misc/lv_txt.c \
	LVGL/src/misc/lv_txt_ap.c \
	LVGL/src/misc/lv_utils.c

# Source files - LVGL widgets
SRCS_LVGL_WIDGETS := \
	LVGL/src/widgets/lv_arc.c \
	LVGL/src/widgets/lv_bar.c \
	LVGL/src/widgets/lv_btn.c \
	LVGL/src/widgets/lv_btnmatrix.c \
	LVGL/src/widgets/lv_canvas.c \
	LVGL/src/widgets/lv_checkbox.c \
	LVGL/src/widgets/lv_dropdown.c \
	LVGL/src/widgets/lv_img.c \
	LVGL/src/widgets/lv_label.c \
	LVGL/src/widgets/lv_line.c \
	LVGL/src/widgets/lv_roller.c \
	LVGL/src/widgets/lv_slider.c \
	LVGL/src/widgets/lv_switch.c \
	LVGL/src/widgets/lv_table.c \
	LVGL/src/widgets/lv_textarea.c \
	LVGL/src/widgets/lv_objx_templ.c

# Source files - LVGL extra (selected)
SRCS_LVGL_EXTRA := \
	LVGL/src/extra/layouts/flex/lv_flex.c \
	LVGL/src/extra/layouts/grid/lv_grid.c \
	LVGL/src/extra/themes/default/lv_theme_default.c \
	LVGL/src/extra/themes/basic/lv_theme_basic.c \
	LVGL/src/extra/themes/mono/lv_theme_mono.c \
	LVGL/src/extra/widgets/tabview/lv_tabview.c \
	LVGL/src/extra/widgets/list/lv_list.c \
	LVGL/src/extra/widgets/imgbtn/lv_imgbtn.c \
	LVGL/src/extra/widgets/msgbox/lv_msgbox.c \
	LVGL/src/extra/widgets/tileview/lv_tileview.c \
	LVGL/src/extra/widgets/colorwheel/lv_colorwheel.c \
	LVGL/src/extra/others/snapshot/lv_snapshot.c \
	LVGL/src/extra/lv_extra.c

# Source files - LVGL port
SRCS_LVGL_PORT := \
	LVGL/lv_port_disp.c \
	LVGL/lv_port_indev.c

# Source files - USER
SRCS_USER := \
	USER/main.c \
	USER/stm32f10x_it.c \
	USER/system_stm32f10x.c

# All source files
SRCS := $(SRCS_CORE) $(SRCS_FREERTOS) $(SRCS_SYSTEM) $(SRCS_HARDWARE) $(SRCS_FWLIB) $(SRCS_USER)
SRCS := $(SRCS) $(SRCS_LVGL) $(SRCS_LVGL_DRAW) $(SRCS_LVGL_FONT) $(SRCS_LVGL_HAL)
SRCS := $(SRCS) $(SRCS_LVGL_MISC) $(SRCS_LVGL_WIDGETS) $(SRCS_LVGL_EXTRA) $(SRCS_LVGL_PORT)
SRCS := $(SRCS) $(SRCS_ASM)

# Object files
OBJS := $(SRCS:.c=.o)
OBJS := $(OBJS:.s=.o)

# 独立于 Keil 的 OBJ/, 避免双工具链互相覆盖对象文件
BUILD_DIR := OBJ_GCC

# Default target
all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin

# Link (注意: -lm 必须放在对象文件之后, 否则 sqrt 等符号无法解析)
$(BUILD_DIR)/$(TARGET).elf: $(OBJS) | $(BUILD_DIR)
	@echo "Linking $@ ..."
	$(CC) $(LDFLAGS) $^ -o $@ -lm
	$(SIZE) $@

# Compile C sources
%.o: %.c
	@echo "CC $<"
	$(CC) $(CFLAGS) -c $< -o $@

# Compile Assembly sources
%.o: %.s
	@echo "AS $<"
	$(AS) $(CFLAGS) -c $< -o $@

# Generate hex
$(BUILD_DIR)/$(TARGET).hex: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

# Generate bin
$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR):
	mkdir -p $@

# Clean
clean:
	rm -f $(OBJS)
	rm -rf $(BUILD_DIR)

.PHONY: all clean
