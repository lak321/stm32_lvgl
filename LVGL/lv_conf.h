/**
 * @file lv_conf.h
 * LVGL v8.3 配置 - STM32F103ZET6 优化版
 * 1.8" LCD (128x160, RGB565) + 64KB RAM
 */

#if 1 /* Set to 1 to enable content */

#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

/*====================
   COLOR SETTINGS
 *====================*/

/* RGB565 - 匹配 1.8" LCD 硬件 */
#define LV_COLOR_DEPTH 16
#define LV_COLOR_16_SWAP 0

/*====================
   MEMORY SETTINGS
 *====================*/

/* STM32F103ZET6 只有 64KB RAM, 谨慎分配 */
#define LV_MEM_CUSTOM 0
#define LV_MEM_SIZE    (32U * 1024U)        /* 32KB LVGL 堆 (sw_rotate 需要分配旋转缓冲) */
#define LV_DISP_ROT_MAX_BUF (10*1024)        /* 旋转缓冲最大 10KB */
#define LV_MEM_BUF_MAX_NUM 16
#define LV_MEMPOOL_ALLOC_FAIL_MSG "lv_mem"

/*====================
   HAL SETTINGS
 *====================*/

/* 使用 TIM4 提供 1ms 滴答（在 lv_port_disp_init 中初始化） */
#define LV_TICK_CUSTOM 0

/*====================
   DISPLAY SETTINGS
 *====================*/

#define LV_HOR_RES_MAX 160
#define LV_VER_RES_MAX 128
#define LV_DPI_DEFAULT 130                     /* 1.8" 屏幕 */

/*====================
   FEATURE CONFIGURATION
 *====================*/

/* 启用字体压缩支持（自定义字体使用 bitmap_format=1） */
#define LV_USE_FONT_COMPRESSED 1

/* 关闭不需要的功能以节省 RAM/Flash */
#define LV_USE_ANIMATION    1   /* 保留动画使界面生动 */
#define LV_USE_SHADOW       1
#define LV_USE_OPA_SCALE    1
#define LV_USE_GROUP        1
#define LV_USE_OBJ_REALIGN  0
#define LV_USE_USER_DATA    1

/* 常用控件 */
#define LV_USE_BTN          1
#define LV_USE_LABEL        1
#define LV_USE_SLIDER       1
#define LV_USE_SWITCH       1
#define LV_USE_BAR          1
#define LV_USE_LINE         1
#define LV_USE_IMG          1
#define LV_USE_CANVAS       1
#define LV_USE_CONT         1
#define LV_USE_PAGE         1
#define LV_USE_ROLLER       1
#define LV_USE_DROPDOWN     1
#define LV_USE_CHART        0   /* 图表较占资源 */

/* Extra widgets - 按需开启 */
#define LV_USE_METER        0
#define LV_USE_TABVIEW      1
#define LV_USE_TILEVIEW     1
#define LV_USE_WIN          0
#define LV_USE_CALENDAR     0
#define LV_USE_KEYBOARD     0
#define LV_USE_MSG          0
#define LV_USE_SPINBOX      0
#define LV_USE_SPINNER      0
#define LV_USE_LIST         1
#define LV_USE_MENU         0
#define LV_USE_LED          0
#define LV_USE_ANIMIMG      0
#define LV_USE_IMGBTN       1
#define LV_USE_SNAPSHOT     0

/* Layouts */
#define LV_USE_FLEX         1
#define LV_USE_GRID         0

/* Themes */
#define LV_USE_THEME_DEFAULT    1
#define LV_THEME_DEFAULT_DARK   1
#define LV_USE_THEME_BASIC      0
#define LV_USE_THEME_MONO       0

/* GPU - STM32F1 无硬件 GPU */
#define LV_USE_GPU_SDL 0
#define LV_USE_GPU_STM32_DMA2D 0
#define LV_USE_GPU_NXP_PXP 0
#define LV_USE_GPU_NXP_VG_LITE 0
#define LV_USE_GPU_ARM2D 0

/*====================
   FONT SETTINGS
 *====================*/

/* 只启用最必要的字体节省 Flash */
#define LV_FONT_MONTSERRAT_8     1
#define LV_FONT_MONTSERRAT_10    0
#define LV_FONT_MONTSERRAT_12    1
#define LV_FONT_MONTSERRAT_16    1
#define LV_FONT_MONTSERRAT_20    0
#define LV_FONT_MONTSERRAT_24    0
#define LV_FONT_MONTSERRAT_28    0
#define LV_FONT_MONTSERRAT_32    0
#define LV_FONT_MONTSERRAT_40    0
#define LV_FONT_MONTSERRAT_48    0

/* 中文字体 (自定义精简版, 仅含用到的30+汉字) */
#define LV_FONT_SIMSUN_16_CJK    0

#define LV_FONT_DEFAULT &lv_font_montserrat_12

/*====================
   OTHERS
 *====================*/

#define LV_USE_LOG 0
#define LV_USE_ASSERT_NULL 0
#define LV_USE_ASSERT_MALLOC 0
#define LV_USE_ASSERT_STYLE 0
#define LV_USE_ASSERT_MEM_INTEGRITY 0

/*====================
   COMPILER SETTINGS
 *====================*/

#define LV_ATTRIBUTE_TICK_INC

/*====================
   BUFFER SETTINGS
 *====================*/

/* 使用 1/10 屏幕大小的行缓冲区节约 RAM */
#define LV_DISP_DEF_REFR_PERIOD 20     /* 20ms 刷新 (DMA 刷屏后性能足够) */

/* 触摸读取周期: 20ms 让滑动更跟手 (默认 30ms) */
#define LV_INDEV_DEF_READ_PERIOD 20

#endif /*LV_CONF_H*/

#endif /*End of lv_conf.h*/
