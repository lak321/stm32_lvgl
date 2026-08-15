#!/bin/bash
TOOLCHAIN=/c/Tools/ARM_GCC/bin/arm-none-eabi-
CC=${TOOLCHAIN}gcc
OBJCOPY=${TOOLCHAIN}objcopy
SIZE=${TOOLCHAIN}size
TARGET=1.8LCD_SPI_DMA
BUILD_DIR=OBJ
MCU="-mcpu=cortex-m3 -mthumb"
SPECS="-specs=nano.specs -specs=nosys.specs"
DEFS="-DUSE_STDPERIPH_DRIVER -DSTM32F10X_HD"
INCLUDES="-I. -ICORE -ISTM32F10x_FWLib/inc -IUSER -ISYSTEM/delay -ISYSTEM/sys -ISYSTEM/usart -IHARDWARE/LED -IHARDWARE/LCD -IHARDWARE/SPI -IHARDWARE/DMA -IHARDWARE/TOUCH -IHARDWARE/PH_SENSOR -IHARDWARE/KEY"
CFLAGS="$MCU $DEFS $INCLUDES -Os -ffunction-sections -fdata-sections -std=c99 -g"
LDFLAGS="$MCU $SPECS -Tstm32f103ze.ld -Wl,--gc-sections -Wl,-Map=$BUILD_DIR/$TARGET.map -g"
mkdir -p $BUILD_DIR

OBJ() { echo "$BUILD_DIR/$(basename $1 .c).o" | sed 's/\.s\.o/\.o/'; }

cc() { echo "CC $1"; $CC $CFLAGS -c $1 -o $2 || exit 1; }

cc CORE/core_cm3.c             $(OBJ CORE/core_cm3.c)
cc CORE/startup_stm32f10x_hd.s $(OBJ CORE/startup_stm32f10x_hd.s)
cc SYSTEM/delay/delay.c        $(OBJ SYSTEM/delay/delay.c)
cc SYSTEM/sys/sys.c            $(OBJ SYSTEM/sys/sys.c)
cc SYSTEM/usart/usart.c        $(OBJ SYSTEM/usart/usart.c)
cc HARDWARE/LED/led.c          $(OBJ HARDWARE/LED/led.c)
cc HARDWARE/LCD/lcd.c          $(OBJ HARDWARE/LCD/lcd.c)
cc HARDWARE/LCD/lcd_init.c     $(OBJ HARDWARE/LCD/lcd_init.c)
cc HARDWARE/SPI/spi.c          $(OBJ HARDWARE/SPI/spi.c)
cc HARDWARE/DMA/dma.c          $(OBJ HARDWARE/DMA/dma.c)
cc HARDWARE/TOUCH/touch.c      $(OBJ HARDWARE/TOUCH/touch.c)
cc HARDWARE/KEY/key.c          $(OBJ HARDWARE/KEY/key.c)
cc HARDWARE/PH_SENSOR/ph_sensor.c $(OBJ HARDWARE/PH_SENSOR/ph_sensor.c)
cc STM32F10x_FWLib/src/misc.c  $(OBJ STM32F10x_FWLib/src/misc.c)
cc STM32F10x_FWLib/src/stm32f10x_dbgmcu.c $(OBJ STM32F10x_FWLib/src/stm32f10x_dbgmcu.c)
cc STM32F10x_FWLib/src/stm32f10x_dma.c    $(OBJ STM32F10x_FWLib/src/stm32f10x_dma.c)
cc STM32F10x_FWLib/src/stm32f10x_gpio.c   $(OBJ STM32F10x_FWLib/src/stm32f10x_gpio.c)
cc STM32F10x_FWLib/src/stm32f10x_rcc.c    $(OBJ STM32F10x_FWLib/src/stm32f10x_rcc.c)
cc STM32F10x_FWLib/src/stm32f10x_spi.c    $(OBJ STM32F10x_FWLib/src/stm32f10x_spi.c)
cc STM32F10x_FWLib/src/stm32f10x_usart.c  $(OBJ STM32F10x_FWLib/src/stm32f10x_usart.c)
cc USER/main.c                 $(OBJ USER/main.c)
cc USER/stm32f10x_it.c         $(OBJ USER/stm32f10x_it.c)
cc USER/system_stm32f10x.c     $(OBJ USER/system_stm32f10x.c)

echo "LD $BUILD_DIR/$TARGET.elf"
$CC $LDFLAGS $BUILD_DIR/*.o -lm -o $BUILD_DIR/$TARGET.elf || exit 1
$SIZE $BUILD_DIR/$TARGET.elf
$OBJCOPY -O ihex $BUILD_DIR/$TARGET.elf $BUILD_DIR/$TARGET.hex
$OBJCOPY -O binary $BUILD_DIR/$TARGET.elf $BUILD_DIR/$TARGET.bin
echo "Done: $BUILD_DIR/$TARGET.hex"
