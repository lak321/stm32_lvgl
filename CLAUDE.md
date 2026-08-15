# stm32_lvgl 项目说明 (鱼缸控制器工程)

> **本工程 (stm32_lvgl) 即"鱼缸控制器工程", 下文简称鱼缸控制器。**

STM32F103ZET6 + 1.8" LCD (ST7735S) + XPT2046 触摸 + LVGL v8.3 + FreeRTOS V9。
硬件 SPI1 + DMA 刷屏。工具链: GCC (build.ps1) + Keil (LCD.uvprojx) 双编译。

## 用户操作习惯与偏好 (重要)

- **沟通**: 全程中文; 汇报简洁直接, 先说结论再列细节; 完成一项再继续下一项。
- **界面语言**: 所有界面文字用中文; 代码注释用中文, 每个函数/关键坐标/设计决策都要有注释。
- **GUI 改动流程** (见下节): 必须先 pc_simulator 模拟验证, 双工具链编译通过, 才算完成。
- **审美偏好**:
  - 深色主题 (0x1a1a2e 背景), 简洁整齐; 文字/状态列要对齐 (名称左对齐、状态固定列)。
  - 图标/UI 参考正规设计 (Material Design 等), 不要临时拼凑形状; 用户不满意的形状要重做, 先给方案再实施。
  - 布局讲究间距/留白/行距均匀, 反复微调直到美观 (用户会具体指出哪里难看)。
- **验证习惯**: 用户重视"真的跑通", 模拟器截图/OCR/像素测量都要做; 声称完成前必须有证据。
- **交互细节**: 模拟器窗口操作 (拖拽/点击) 受遮挡和屏保影响不稳定, 验证前先把窗口置前台、必要时点击唤醒。
- **设计先审 (2026-08-15 起, 重要)**: 新设计/改动的图标或 UI 界面, 必须先展示给用户看
  (模拟器截图 + 布局/颜色/间距说明), 用户明确同意后才能继续实施或烧录。
  不要自行一路做完再给结果。
- **烧录先问 (2026-08-15 起, 重要)**: 烧录真机前必须先询问用户确认, 得到同意后才烧。
  即使固件已编译好、模拟器已验证通过, 也不得自行烧录。

## 中文字库维护 (重要)

界面所有中文文字都来自自定义字库 `LVGL/src/font/my_font_chinese.c`
(由 SimSun.woff 生成, 14px)。**字库只包含用到的字, 不是全字库。**

**规则: 只要在界面代码 (GUI_App.c 等) 中用到新的汉字, 就必须当场自动同步字库, 否则该字显示为空白。**

自动执行流程 (不需要等用户提醒):

1. 把新出现的汉字追加到 `tools/font_chars.txt` 末尾
2. 运行 `node tools/build_font.js` 重新生成字库
3. 重新编译 (build.ps1 / Keil) 验证
4. **把新生成的 `LVGL/src/font/my_font_chinese.c` 同步到 pc_simulator** (见下节)

如果字库中缺少某字导致界面显示空白, 同样按此流程补字。

`tools/font_chars.txt` 是字库的字符清单 (当前含 37 个汉字), 是唯一需要维护的文件。
`tools/build_font.js` 自动调用 lv_font_conv 生成字库, 并备份旧字库到 `.bak`。

## GUI 改动 → PC 模拟器验证 (重要)

**规则: 界面代码 (GUI_App.c / GUI_App.h / 字库 / 图标) 改动后, 必须先在
`C:\Users\35391\Desktop\鱼缸控制器\pc_simulator\` 里模拟运行验证, 再谈烧录。**

pc_simulator 是嵌入式 GUI 的 PC 模拟环境 (SDL 窗口 160x128 x3 放大),
鼠标即触摸: 左键点击 = 触摸, 拖拽 = tileview 滑动翻页。

自动执行流程:

1. 同步源码 (嵌入式 → 模拟器, 只拷贝不改):
   - `HARDWARE/GUI/GUI_App.c` → `pc_simulator/GUI_App.c`
   - `HARDWARE/GUI/GUI_App.h` → `pc_simulator/GUI_App.h`
   - 若字库/图标有更新: `LVGL/src/font/my_font_chinese.c`、`lv_icons.c` → `pc_simulator/lvgl/src/font/`
   - 拷贝后校验哈希, GUI_App.c/h 必须与嵌入式**逐字节一致** (模拟器副本禁止直接改)
2. 编译: `powershell -ExecutionPolicy Bypass -File build.ps1` (在 pc_simulator 目录,
   脚本自动经 `C:\pc_sim` junction 编译, 解决中文路径链接问题; 产物在 `bin/main.exe`)
3. 运行 `bin\main.exe`, 验证: 各页面渲染正确 (深色背景)、中文无空白字、点击/拖拽交互正常

注意事项:

- `pc_simulator/rtc.h` + `rtc_pc.c` 是模拟器专用 RTC stub (映射 PC 本地时间), 不参与同步。
- `pc_simulator/main.c` 有两处模拟器专用修复, **不要回写嵌入式**:
  - 不设 `lv_group_set_default()` (否则按钮自动入组聚焦 → tileview 自动滚动到按钮页)
  - 主题用深色 (`lv_conf.h` 的 `LV_THEME_DEFAULT_DARK 1`, 与嵌入式一致;
    浅色主题会让 tileview 盖浅色背景)
- 嵌入式侧的 GUI 代码保持与模拟器同一份, 模拟器验证通过后才算 GUI 改动完成。

## 构建

- GCC: `powershell -ExecutionPolicy Bypass -File build.ps1`
  - 输出: `OBJ_GCC/1.8LCD_SPI_DMA.hex` (独立目录, 与 Keil 的 OBJ/ 互不干扰)
- Keil: 打开 `USER/LCD.uvprojx` 编译, 输出 `OBJ/1.8LCD_SPI_DMA` (axf/hex)
- **双工具链目录隔离**: GCC 用 `OBJ_GCC/`, Keil 用 `OBJ/`。
  不要把两者输出到同一目录, 否则对象文件互相覆盖 (GCC ELF .o 会使 Keil 增量链接报
  L6242E wchart 冲突, 反之亦然)。若已冲突, 对 Keil 用 `-r` 全量重建即可恢复。
- **Keil 编译前先关 UV4 GUI 实例 (2026-08-15 起)**: 若 UV4.exe 已在运行, `UV4 -b` 会把
  命令交给 GUI 实例, 造成"编译成功但 hex 未更新"的假象, 且 GUI 保存工程时会用旧配置
  覆盖磁盘上的 LCD.uvprojx (导致新增源文件丢失)。编译前 `taskkill /F /IM UV4.exe` 后再
  用命令行编译。

## 触摸相关 (FreeRTOS 移植后的注意事项)

- 触摸与 LCD 共用 SPI1。触摸读取对时序敏感, `touch_read` 中已用 `__disable_irq()`
  保护 (见 LVGL/lv_port_indev.c), 防止 SysTick/TIM4 周期中断破坏 XPT2046 SPI 时序。
- 触摸坐标校验失败时不更新坐标 (见 HARDWARE/TOUCH/touch.c), 避免误触。

## 内存与画布 (重要)

- 刷屏双画布 `LVGL/lv_port_disp.c`: `buf_1/buf_2[160*16]`, `lv_disp_draw_buf_init(..., 160*16)`。
  **画布必须保持 160x16 (整屏 1/8 高度), 不要试图缩成 160x8 省 RAM**:
  实测 160x8 真机 tileview 滑动时图标形变/拉伸, 160x16 正常 (2026-08-15 真机验证通过)。
- 内存预算: GCC bss≈58KB (画布 160x16 后), 总占用 ≈57.1KB/64KB, 剩余 ≈6.9KB。
- FreeRTOS 堆: `configTOTAL_HEAP_SIZE` 12KB (16K→12K, 实测需求峰值 ≈6.1KB, 已留余量)。
- LVGL 堆: `lv_conf.h` 的 `LV_MEM_SIZE` 保持 32KB (24KB 实测主界面分配失败, 不要再减)。
- 若需省 RAM, 优先考虑: 精简 LVGL 功能宏、压缩静态 buffer, 而不是动画布高度。

## 版本号规则 (2026-08-15 起)

- 启动页底部显示版本号 (GUI_App.c 的 `GUI_VERSION` 宏, 当前 V1.1)。
- **每次程序有改动 (功能/界面/图标/bug 修复), 版本号 +0.1**, 与代码改动一起提交。
- 显示: 启动页 V1.x 标签。

## Git 版本控制 (2026-08-15 起)

- 工程根目录已有 git 仓库 (首次提交 09592ca)。**每次程序改动完成并验证通过后,
  自动 git commit**, 提交信息格式: `V1.x: 本次改动摘要`。
- 提交时机: GUI 改动模拟器验证通过 + 双工具链编译通过后, 与版本号更新一起提交。
- 构建产物不入库 (.gitignore 已排除 OBJ/OBJ_GCC/hex 等); 废弃的 15MB 全量字库
  my_font_simsun_16.c 不入库。
- GitHub 远程未配置 (网络问题挂起); 配置后推送到 lak321 的仓库。

## 时间设置

- RTC 驱动: HARDWARE/RTC/rtc.c, 时钟源 LSE 优先 / LSI 回退。
- 设置页 → 设置时间 → 用 +/- 调整年月日时分秒。

## DSH 持久插件开发经验 (2026-08-15, 鱼缸控制器文件树)

工程文件树 = 两个持久插件 (安装在 `C:\Users\35391\.dsh\profiles\node_modules\@deepseek-ai\`):
- `dsh-filetree` (Host): 注册 `/api/filetree` HTTP 路由 (list/read/write, 用 fs service)
- `dsh-client-ui-filetree` (Client): 会话视图 **"文件"页签** (conversation.view, id=files,
  order=20, label=文件): 目录树 + VSCode 风格编辑器 (C 语法高亮/行号/自动缩进/状态栏),
  根目录 = 会话 cwd (切换工程自动跟随)
- 启用: `C:\Users\35391\.dsh\profiles\web\cordis.patch.yml` 的 insert 两行
- **不改 sidebar.workspaces** (保留原工作区/会话浏览, 可切换工程)

**分享仓库 (2026-08-15 起)**: `C:\Users\35391\Desktop\鱼缸控制器\dsh-filetree\`
- 已整理通用版 + README + MIT LICENSE + install 配置示例, 首次提交 ba2f87e
- **待办: 推 GitHub** (等网络恢复, 用户在 GitHub 建空仓库 `dsh-filetree` 后告诉我地址推送);
  之后可 PR awesome-dsh-plugin / 提交 WhaleHub 插件市场
- **注意**: host 插件曾被人为改成硬编码 stm32_lvgl 路径, 分享/通用版必须用
  fs.resolve 相对工作区或客户端绝对路径 (cwd 跟随), 禁用固定 ROOT

**踩过的坑 (必须遵守)**:
1. **single slot shadow 必须用更低 priority**: `sidebar.workspaces` 是 single slot,
   shipped (x6) 已在 priority 0 注册; 新插件若也 priority 0 → loader 报
   "already has a registration at priority 0 — register at a different priority
   to shadow it (lowest renders)" → **整个 loader entry 加载失败**。
   解法: 注册时 `{ name: 'sidebar.workspaces', priority: -1 }` (负数, 最低渲染)。
2. **client 插件必须导出 `exports.inject` (依赖列表)**: 如 `const inject = ["slots"]`,
   否则 ctx.slots 不可用, apply 静默失效。
3. **client.js 是 `window.__ModuleLoader__.load({id, factory})` 格式**, factory 内
   `require("react")` 等; 导出 `exports.apply` / `exports.inject`。
4. **动态 Cordis 插件 (临时) 的 UI 刷新页面后丢失**, 且 DSH 进程重启后定义消失;
   持久功能必须做成正式插件包 + cordis.patch.yml 启用。
5. **改持久插件 client.js 后无需重建 Web 包**, HTTP 拉取即新内容, 但 loader 启动
   时加载失败需要**重启 DSH** (杀 node dsh 进程 + `npx -y @deepseek-ai/dsh web`)。
6. 重启 DSH 会中断当前会话 (agent 可能失联), 重启前先确认代码正确。
