# 鱼缸控制器 (stm32_lvgl)

基于 **STM32F103ZET6** + **1.8" TFT LCD** + **LVGL v8.3** + **FreeRTOS** 的智能鱼缸控制器。

## ✨ 功能

- **主界面**：日期/星期/时间（分色显示）+ 温度 / pH / TDS / 水位 水质数据 + 8 个设备开关状态
- **8 设备控制**：CO₂ / 鱼缸灯 / 氧气泵 / 鱼缸过滤 / 鱼缸加热 / 喂食 / 补水 / 排水 —— 图标页左右滑动切换，点击图标即开关设备
- **设置页**：设置时间（年月日时分秒，+/- 调整）
- **屏保**：自动进入，显示时间与水质摘要
- **启动页**：豆包鲸鱼 logo（蓝白紫渐变 + 黑眼）+ 版本号，5 秒进度条后进入主界面

## 🔧 硬件

| 部件 | 型号 |
|---|---|
| 主控 | STM32F103ZET6 (Cortex-M3, 64KB RAM / 512KB Flash) |
| 屏幕 | 1.8" TFT LCD (ST7735S, 160x128 横屏) |
| 触摸 | XPT2046 电阻触摸 |
| 驱动 | 硬件 SPI1 + DMA 刷屏 |

## 📦 软件栈

- LVGL **v8.3**（图形库，双缓冲 160x16 画布）
- FreeRTOS **V9**（任务调度）
- STM32 标准外设库

## 🛠️ 构建

双工具链，输出目录互相隔离（避免对象文件冲突）：

| 工具链 | 命令 | 输出 |
|---|---|---|
| GCC (arm-none-eabi) | `powershell -ExecutionPolicy Bypass -File build.ps1` | `OBJ_GCC/1.8LCD_SPI_DMA.hex` |
| Keil MDK | 打开 `USER/LCD.uvprojx` 编译 | `OBJ/` |

> ⚠️ Keil 编译前请先关闭 UV4 GUI 实例（`taskkill /F /IM UV4.exe`），否则命令行编译可能被 GUI 接管导致 hex 不更新。

## 📂 目录结构

```
├── CORE/                  # 启动文件 / core_cm3
├── FreeRTOS/              # RTOS 内核
├── HARDWARE/
│   ├── DMA/  GUI/  KEY/   # 外设驱动
│   ├── LCD/  LED/  RTC/   # GUI 界面代码
│   ├── PH_SENSOR/  SPI/  TOUCH/
├── LVGL/                  # LVGL 图形库 + 配置 + 图标/字库
├── STM32F10x_FWLib/       # 标准外设库
├── SYSTEM/
├── tools/                 # 图标/字库生成脚本 (gen_icons.js, build_font.js)
├── USER/                  # main.c / 工程文件
└── OBJ_GCC/  OBJ/         # 构建产物 (不入库)
```

## 🎨 GUI 说明

- **图标**：`tools/gen_icons.js` 程序化生成 LVGL 4-bit 抗锯齿位图（`LVGL/src/font/lv_icons.c`）
- **中文字库**：自定义字库 `my_font_chinese.c`，只含用到的汉字，新增汉字需同步 `tools/font_chars.txt` 并重建
- **PC 模拟器**：`pc_simulator/`（SDL 模拟，鼠标=触摸），GUI 改动先在模拟器验证再烧录真机

## 📌 版本

| 版本 | 内容 |
|---|---|
| V1.1 | 启动页重设计（豆包鲸鱼 logo + 蓝白紫渐变）、alpha 透明修复、版本号机制 |

## 📄 License

MIT
