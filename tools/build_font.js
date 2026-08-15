/**
 * build_font.js - 从 tools/font_chars.txt 重新生成 LVGL 中文字库
 *
 * 用法: node tools/build_font.js
 *
 * 添加新字流程:
 *   1. 在 tools/font_chars.txt 末尾追加新汉字 (比如 "开关")
 *   2. 运行 node tools/build_font.js
 *   3. 字库 my_font_chinese.c 自动更新, 无需手动改字库
 */
const fs = require('fs');
const path = require('path');
const { execSync } = require('child_process');

const ROOT = path.resolve(__dirname, '..');
const CHARS_FILE = path.join(__dirname, 'font_chars.txt');
const FONT_FILE = path.join(ROOT, 'LVGL', 'src', 'font', 'my_font_chinese.c');

// 字体转换工具配置 (与 add_font 生成时一致)
const SIMSUN = 'C:/Users/35391/Desktop/鱼缸控制器/pc_simulator/lvgl/scripts/built_in_font/SimSun.woff';
const MONTSERRAT = 'C:/Users/35391/Desktop/鱼缸控制器/pc_simulator/lvgl/scripts/built_in_font/Montserrat-Medium.ttf';
const FONT_SIZE = 14;
const BPP = 4;

function main() {
    if (!fs.existsSync(CHARS_FILE)) {
        console.error(`缺少字符清单: ${CHARS_FILE}`);
        process.exit(1);
    }

    // 读取并去重字符
    const raw = fs.readFileSync(CHARS_FILE, 'utf8');
    const symbols = [...new Set(raw.replace(/[\s\r\n]/g, ''))].join('');
    console.log(`[build_font] 生成 ${symbols.length} 个汉字: ${symbols}`);

    // 备份旧字库
    if (fs.existsSync(FONT_FILE)) {
        fs.copyFileSync(FONT_FILE, FONT_FILE + '.bak');
    }

    const cmd = `npx --yes lv_font_conv `
        + `--font "${MONTSERRAT}" -r 0x20-0x7F,0xB0,0x2022 `
        + `--font "${SIMSUN}" --symbols "${symbols}" `
        + `--size ${FONT_SIZE} --bpp ${BPP} --format lvgl `
        + `-o "${FONT_FILE}"`;

    console.log('[build_font] 运行 lv_font_conv ...');
    execSync(cmd, { stdio: 'inherit', cwd: ROOT });
    console.log('[build_font] ✅ 字库已更新');
}

main();
