/**
 * gen_icons.js - 生成鱼缸控制器设备图标的 LVGL 4-bit 抗锯齿位图 C 数组
 *
 * 用法: node tools/gen_icons.js > LVGL/src/font/lv_icons.c
 *
 * 输出: 6 个 48x48 的 LV_IMG_CF_ALPHA_4BIT 位图 (仅形状, 运行时 recolor 染色)
 *   ALPHA_4BIT: 每像素 4-bit alpha (16 级灰度), 抗锯齿平滑边缘
 *   颜色统一用 recolor 染色 (开=绿, 关=红)
 *
 * 抗锯齿原理: 对每个像素做 4x4 超采样, 统计 16 个子采样点落在
 * 图形内部的个数 (0-15), 即为该像素的 alpha 值。圆形/圆弧/斜线
 * 边缘产生部分覆盖的灰度像素, 消除 1-bit 位图的硬台阶。
 * (升级自原 ALPHA_1BIT: 只有 0/255 两档, 滑动时边缘锯齿明显)
 */
const SIZE = 48;   /* 提高分辨率, 图标更清晰 */

// ========== 基础绘图原语 ==========
// 所有原语都是"点 (x,y) 是否落在形状内"的判定函数, 返回 true/false。
// 坐标均为 48x48 逻辑像素, 支持小数 (抗锯齿超采样会传入 0.5 偏移的坐标)。

/** 实心圆: 圆心(cx,cy), 半径 r — 距离平方 <= r² */
const circle = (x, y, cx, cy, r) => {
  const dx = x - cx, dy = y - cy;
  return dx*dx + dy*dy <= r*r;
};
/** 圆环带: 圆心(cx,cy), 内径 r1 ~ 外径 r2 — 用于画空心圆/气泡壁 */
const ring = (x, y, cx, cy, r1, r2) => {
  const dx = x - cx, dy = y - cy;
  const d2 = dx*dx + dy*dy;
  return d2 >= r1*r1 && d2 <= r2*r2;
};
/** 水平线段: x 从 x1 到 x2, 中心线 y=cy, 半厚度 th */
const hline = (x, y, x1, x2, cy, th) => y >= cy-th && y <= cy+th && x >= x1 && x <= x2;
/** 竖直线段: y 从 y1 到 y2, 中心线 x=cx, 半厚度 th */
const vline = (x, y, y1, y2, cx, th) => x >= cx-th && x <= cx+th && y >= y1 && y <= y2;
/** 实心矩形: 左上(x1,y1) 右下(x2,y2) */
const rect = (x, y, x1, y1, x2, y2) => x >= x1 && x <= x2 && y >= y1 && y <= y2;
/** 斜线段: 从(x1,y1)到(x2,y2)的粗线段, 半厚度 th — 用于斜线/弯管/光芒 */
const diag = (x, y, x1, y1, x2, y2, th) => distToSeg(x,y,x1,y1,x2,y2) <= th;
/** 点到线段的最短距离 (投影求最近点再量距离) */
function distToSeg(px, py, x1, y1, x2, y2) {
  const dx = x2-x1, dy = y2-y1;
  const len2 = dx*dx + dy*dy;
  let t = ((px-x1)*dx + (py-y1)*dy) / (len2 || 1);   // 投影参数 t∈[0,1]
  t = Math.max(0, Math.min(1, t));
  const cx = x1 + t*dx, cy = y1 + t*dy;              // 线段上最近点
  return Math.hypot(px-cx, py-cy);
}
/** 椭圆填充: 中心(cx,cy), 半轴 rx/ry — ((x-cx)/rx)²+((y-cy)/ry)² <= 1 */
const ellipse = (x, y, cx, cy, rx, ry) => {
  const dx = (x - cx) / rx, dy = (y - cy) / ry;
  return dx*dx + dy*dy <= 1;
};
/** 圆弧带: 圆心(cx,cy), 半径 r1~r2, 角度范围 a1°~a2° (数学角, 0°=右, 逆时针) */
function arc(x, y, cx, cy, r1, r2, a1, a2) {
  const dx = x - cx, dy = y - cy;
  const d = Math.hypot(dx, dy);
  if (d < r1 || d > r2) return false;
  let a = Math.atan2(dy, dx) * 180 / Math.PI;        // -180..180
  a = ((a - a1) % 360 + 360) % 360 + a1;             // 归一化到 [a1, a1+360)
  return a <= a2;
}
/** 旋转椭圆: 把点 (x,y) 绕中心 (cx,cy) 旋转 deg 度后再代入椭圆方程
 *  (deg 正 = 逆时针, 即椭圆顺时针倾斜时传正角度) */
const rotEllipse = (x, y, cx, cy, rx, ry, deg) => {
  const a = deg * Math.PI / 180;
  const dx = x - cx, dy = y - cy;
  const rx2 = dx * Math.cos(a) + dy * Math.sin(a);
  const ry2 = -dx * Math.sin(a) + dy * Math.cos(a);
  return (rx2/rx)*(rx2/rx) + (ry2/ry)*(ry2/ry) <= 1;
};
/** 圆角矩形内部填充: 中部矩形 + 四角四分之一圆弧 */
function fillRect(x, y, x1, y1, x2, y2, r) {
  if (rect(x,y, x1,y1, x2,y2)) {
    if (x >= x1+r && x <= x2-r) return true;         // 水平中部 (避开圆角)
    if (y >= y1+r && y <= y2-r) return true;         // 垂直中部
    if (circle(x,y, x1+r,y1+r, r) || circle(x,y, x2-r,y1+r, r) ||
        circle(x,y, x1+r,y2-r, r) || circle(x,y, x2-r,y2-r, r)) return true;  // 四角
  }
  return false;
}

// ========== 图标定义 (48x48, 中心约 24,24) ==========
//
// 每个图标是一个"点命中测试"函数: 输入像素坐标 (x,y), 返回该点是否属于图标。
// 所有形状用数学原语描述 (圆/环/线段/矩形), 支持任意坐标。
// 输出为单色剪影位图 (LV_IMG_CF_ALPHA_4BIT), 运行时用 lv_obj_set_style_img_recolor
// 按设备主题色染色 (如 CO2 绿 / 灯橙 / 泵青 / 滤青 / 热红 / 设置灰)。
// 注意: 剪影只能"加"形状不能"减"形状, 所以镂空效果 (如齿轮中心孔) 用
// 独立的小形状表达, 而不是布尔减法。

// 1. 二氧化碳: 气泡团 —— 6 个大小错落的圆环气泡, 象征 CO2 溶于水产生的气泡
//    圆环 ring(x,y,cx,cy,r1,r2): 内径 r1~外径 r2 的圆环带 (气泡壁),
//    圆心分散在画面各处避免重叠成整块
function icon_co2(x, y) {
  if (ring(x,y, 16,18, 5,7.5)) return true;    // 左上大泡: 中心(16,18), 壁厚 2.5
  if (ring(x,y, 29,15, 4,6.5)) return true;    // 右上泡: 中心(29,15), 略小
  if (ring(x,y, 23,28, 4.5,7)) return true;    // 中央泡: 中心(23,28), 中号
  if (ring(x,y, 34,27, 3.5,5.5)) return true;  // 右下泡: 中心(34,27), 小号
  if (ring(x,y, 18,36, 3.5,5.5)) return true;  // 左下泡: 中心(18,36), 小号
  if (ring(x,y, 29,36, 2.5,4.5)) return true;  // 底部泡: 中心(29,36), 最小
  return false;
}

// 圆角矩形边框: 四角画圆弧 + 四边画粗线, 得到圆角矩形轮廓
function ringRect(x, y, x1, y1, x2, y2, r) {
  // 四角圆弧 (圆角半径 r)
  if (circle(x,y, x1+r,y1+r, r) || circle(x,y, x2-r,y1+r, r) ||
      circle(x,y, x1+r,y2-r, r) || circle(x,y, x2-r,y2-r, r)) return true;
  // 四条边 (宽度由 r 决定)
  if (x>=x1 && x<=x2 && (Math.abs(y-y1)<=r || Math.abs(y-y2)<=r)) return true;
  if (y>=y1 && y<=y2 && (Math.abs(x-x1)<=r || Math.abs(x-x2)<=r)) return true;
  return false;
}

// 2. 鱼缸灯: 太阳 —— 中心实心圆 + 8 根光芒, 直观表达"光源"
//    光芒用 distToSeg 画 8 条从半径 13.5 伸到 19 的粗线段 (厚 2px)
function icon_light(x, y) {
  if (circle(x,y, 24,24, 10)) return true;      // 太阳圆: 中心(24,24) 半径10
  for (let i=0; i<8; i++) {                     // 8 根光芒, 每 45° 一根
    const a = i*Math.PI/4;                      // 当前光芒角度
    if (distToSeg(x,y, 24+Math.cos(a)*13.5, 24+Math.sin(a)*13.5,
                       24+Math.cos(a)*19,   24+Math.sin(a)*19) <= 2) return true;
  }
  return false;
}

// 3. 氧气泵: 气石条 + 上升气泡 —— 底部一条气石 (增氧器材), 上方气泡从小到大上升
//    气泡用实心圆 (非圆环): 实心小圆在 48px 下辨识度更高
function icon_oxygen(x, y) {
  if (fillRect(x,y, 14,40, 34,45, 2)) return true;    // 气石条: 底部水平圆角条
  if (circle(x,y, 16,34, 2)) return true;             // 气泡1: 紧贴气石左上
  if (circle(x,y, 22,30, 2)) return true;             // 气泡2: 中左
  if (circle(x,y, 28,32, 1.8)) return true;           // 气泡3: 中右
  if (circle(x,y, 18,25, 1.8)) return true;           // 气泡4: 偏左上升
  if (circle(x,y, 25,21, 1.8)) return true;           // 气泡5: 中上
  if (circle(x,y, 21,14, 1.5)) return true;           // 气泡6: 顶部最小 (透视感)
  return false;
}

// 4. 鱼缸过滤: 挂壁瀑布过滤 HOB —— 最常见的成品缸过滤器造型:
//    盒体挂在缸壁外沿, 水从底部出水嘴流出成瀑布落回缸里
function icon_filter(x, y) {
  if (fillRect(x,y, 13,10, 35,22, 2)) return true;    // 过滤盒体 (圆角矩形填充)
  if (ringRect(x,y, 13,10, 35,22, 2)) return true;    // 盒体外框 (描边, 强调轮廓)
  if (fillRect(x,y, 22,22, 30,26, 1.5)) return true;  // 出水嘴: 盒底中央向下凸出
  if (vline(x,y, 26,41, 23, 1)) return true;          // 瀑布水流1 (竖线)
  if (vline(x,y, 26,41, 27, 1)) return true;          // 瀑布水流2
  if (hline(x,y, 6,42, 43, 1.5)) return true;         // 缸壁: 底部贯穿横线
  return false;
}

// 5. 鱼缸加热: 温度计 —— 温度计比"火焰"更直接表达加热控温:
//    竖管 + 底部球泡 + 右侧 4 格刻度 + 管中下半段液柱
function icon_heater(x, y) {
  if (fillRect(x,y, 22,5, 26,34, 2)) return true;     // 管身: 竖长圆角条
  if (circle(x,y, 24,41, 6)) return true;             // 球泡: 管底大圆 (感温泡)
  if (hline(x,y, 26,32, 11, 1.2)) return true;        // 刻度1: 管右侧短横线
  if (hline(x,y, 26,32, 17, 1.2)) return true;        // 刻度2 (间距 6px)
  if (hline(x,y, 26,32, 23, 1.2)) return true;        // 刻度3
  if (hline(x,y, 26,32, 29, 1.2)) return true;        // 刻度4
  if (fillRect(x,y, 23,28, 25,38, 1)) return true;    // 液柱: 管中下半段填充 (红色素)
  return false;
}

// 7. 喂食: 鱼食罐 + 落下的鱼食颗粒 + 水面 —— 表达"自动喂食器投食"
//    罐体在上方, 3 粒鱼食从罐口落下 (大小递减有透视), 底部横线为水面
function icon_feeding(x, y) {
  if (fillRect(x,y, 17,14, 31,32, 3)) return true;    // 罐体: 圆角矩形
  if (fillRect(x,y, 14,6, 34,13, 2)) return true;     // 罐盖: 比罐体略宽 (有盖沿)
  if (circle(x,y, 20,38, 1.6)) return true;           // 鱼食1: 刚落下 (大)
  if (circle(x,y, 26,35, 1.4)) return true;           // 鱼食2: 空中 (中)
  if (circle(x,y, 23,42, 1.6)) return true;           // 鱼食3: 将入水 (大)
  if (hline(x,y, 6,42, 45, 1.2)) return true;         // 水面: 底部横线
  return false;
}

// 8. 补水: 水滴(圆润teardrop) + 加号 —— "加水" 语义 (蓝色主题)
//    水滴轮廓参考 Material Design water-plus 风格:
//    底部大圆 + 顶部二次曲线平滑收尖 (不是生硬的圆+直线锥形),
//    二次曲线在 y=28 与圆边平滑衔接, 避免接缝台阶
function icon_refill(x, y) {
  // 水滴圆底: 中心(16,36) 半径10 → 覆盖 y 26-46
  if (circle(x, y, 16, 36, 10)) return true;
  // 顶部二次收尖: y 28→10, 半宽 6→0 (二次曲线, 肩部圆润)
  const t = (28 - y) / 18;
  if (y >= 10 && y <= 28) {
    const halfw = 6 * (1 - t) * (1 - t);
    if (Math.abs(x - 16) <= halfw) return true;
  }
  // 加号: 竖线 + 横线 (中心 33,26, 宽高各 8)
  if (vline(x, y, 22, 30, 33, 1.6)) return true;
  if (hline(x, y, 29, 37, 26, 1.6)) return true;
  return false;
}

// 9. 排水: 水滴(圆润teardrop) + 减号 —— "排水" 语义 (青绿主题)
function icon_drain(x, y) {
  if (circle(x, y, 16, 36, 10)) return true;
  const t = (28 - y) / 18;
  if (y >= 10 && y <= 28) {
    const halfw = 6 * (1 - t) * (1 - t);
    if (Math.abs(x - 16) <= halfw) return true;
  }
  if (hline(x, y, 28, 38, 26, 1.6)) return true;          // 减号: 横线 (中心 33,26)
  return false;
}

// 10. 设置: 经典实心齿轮 —— 实心圆盘 + 8 根径向粗齿 + 中心孔
//    齿用 distToSeg 画 8 条从半径 11 伸到 17.5 的粗线段 (厚 2.3px),
//    中心孔用独立小圆表达 (剪影模型无法做减法)
function icon_settings(x, y) {
  const cx=24, cy=24;                                 // 齿轮中心
  if (circle(x,y, cx,cy, 12)) return true;            // 实心盘: 半径 12
  for (let i=0; i<8; i++) {                           // 8 个齿, 每 45° 一个
    const a = i*Math.PI/4;                            // 齿的径向角度
    if (distToSeg(x,y, cx+Math.cos(a)*11, cy+Math.sin(a)*11,
                        cx+Math.cos(a)*17.5, cy+Math.sin(a)*17.5) <= 2.3) return true;
  }
  if (circle(x,y, cx,cy, 4.5)) return true;           // 中心孔: 半径 4.5
  return false;
}

// 10. 鱼缸 logo: 启动页品牌图标 —— 圆角矩形缸体 + 水波 + 气泡 + 缸底砂石
//    造型参考 Material Design aquarium 类图标: 粗轮廓缸壁, 缸内一条起伏水线,
//    水线下 2 个气泡, 缸底 3 粒砂石。整体是"缸 + 水"的完整剪影。
function icon_tank(x, y) {
  // 缸体外框: 圆角矩形轮廓 (x 11-37, y 8-41, 圆角半径 4 → 壁厚 4px)
  if (ringRect(x,y, 11,8, 37,41, 4)) return true;
  // 水线: 缸内起伏波纹 (3 段折线, y 16-20, 半厚 1.2)
  if (distToSeg(x,y, 14,20, 20,16) <= 1.2) return true;   // ↘ 第一段
  if (distToSeg(x,y, 20,16, 26,20) <= 1.2) return true;   // ↗ 第二段
  if (distToSeg(x,y, 26,20, 32,16) <= 1.2) return true;   // ↘ 第三段
  // 气泡: 水线下 2 个实心小圆 (大小错落)
  if (circle(x,y, 17,27, 2)) return true;                 // 大气泡: 偏左
  if (circle(x,y, 25,30, 1.5)) return true;               // 小气泡: 偏右下
  // 缸底砂石: 3 粒小圆 (贴缸底 y≈37-38)
  if (circle(x,y, 16,37, 1.6)) return true;               // 砂石1: 左
  if (circle(x,y, 23,38, 1.6)) return true;               // 砂石2: 中
  if (circle(x,y, 30,37, 1.6)) return true;               // 砂石3: 右
  return false;
}

// ========== 鲸鱼 logo 候选方案 (参考 DeepSeek 鲸鱼) ==========
// 4 个候选造型, 由选择页展示, 用户选定后再用于欢迎页。

// A. 头右新月尾: 椭圆身体 + 圆润头 + 向左上扬起的新月形尾巴 (当前版)
function icon_whale_a(x, y) {
  // 身体: 横向椭圆 (中心 20,27, 半轴 12x8 → x 8-32, y 19-35)
  if (ellipse(x, y, 20, 27, 12, 8)) return true;
  // 头部: 圆润大圆 (中心 33,25, r 7.5 → 与身体右端融合成圆头)
  if (circle(x, y, 33, 25, 7.5)) return true;
  // 尾巴上叶: 根部深入身体(10,26)向左上扬起, 3 段折线厚度递减 (新月形)
  if (distToSeg(x,y, 10,26, 5,19, 2.8) <= 2.8) return true;   // 根部: 加粗斜向左上
  if (distToSeg(x,y, 5,19, 3,14, 2.2) <= 2.2) return true;   // 中段: 更陡
  if (distToSeg(x,y, 3,14, 2,10, 1.6) <= 1.6) return true;   // 尾尖: 上翘收细
  // 尾巴下缘: 根部向下的小弧度 (增加游动感)
  if (distToSeg(x,y, 10,26, 8,30, 1.3) <= 1.3) return true;
  return false;
}

// B. 逗号卷尾: 大圆头 + 身体向左收细成锥形 + 尾巴卷起 —— DeepSeek 抽象风
function icon_whale_b(x, y) {
  if (circle(x, y, 33, 24, 8.5)) return true;               // 头: 大圆
  // 身体锥形: x 12-30, 半宽从 6.5 线性减到 1.5 (左端细, 像逗号)
  if (x >= 12 && x <= 30) {
    const t = (30 - x) / 18;                                // 0(右) ~ 1(左)
    const halfw = 1.5 + 5 * t;
    if (Math.abs(y - 24) <= halfw) return true;
  }
  // 尾巴: 从身体左端向上卷起
  if (distToSeg(x,y, 12,24, 7,15, 2.2) <= 2.2) return true;
  if (distToSeg(x,y, 7,15, 4,10, 1.6) <= 1.6) return true;
  return false;
}

// C. 斜向游动: 整条鲸鱼沿 -18° 倾斜, 头低尾高, 动感姿态
function icon_whale_c(x, y) {
  // 身体: 旋转椭圆 (中心 24,28, 半轴 13x7, 倾角 -18°)
  if (rotEllipse(x, y, 24, 28, 13, 7, -18)) return true;
  // 头部: 圆 (中心 34,26, r 7 → 斜向上方融合)
  if (circle(x, y, 34, 26, 7)) return true;
  // 尾巴: 沿斜向扬起 (从身体左端到左上)
  if (distToSeg(x,y, 12,32, 7,25, 2.4) <= 2.4) return true;
  if (distToSeg(x,y, 7,25, 4,18, 1.8) <= 1.8) return true;
  return false;
}

// D. 圆胖幼鲸: 更圆更短的身体 + 短小上翘尾, 可爱风格
function icon_whale_d(x, y) {
  if (ellipse(x, y, 23, 27, 13, 9.5)) return true;          // 身体: 圆胖椭圆
  if (circle(x, y, 33, 26, 8)) return true;                 // 头: 圆
  if (distToSeg(x,y, 11,28, 8,20, 2.6) <= 2.6) return true; // 短尾上翘
  if (distToSeg(x,y, 8,20, 7,16, 2.0) <= 2.0) return true;
  return false;
}

// E. DeepSeek 官方风格: 流线水滴头(带吻部) + 身体向左收细 + 上扬月牙尾 (头朝右)
//    头部不是纯圆球: 前端有渐尖的吻部(嘴), 头呈水滴形, 更有鲸鱼特征。
//    (眼睛由显示层叠加 icon_eye 白色圆点实现)
function icon_whale_e(x, y) {
  if (circle(x, y, 33, 24, 8.5)) return true;               // 头部主体: 大圆
  // 吻部: 头前端(右)渐尖成圆润钝嘴, x 39.5-45, 半宽 3.2→1.2 (水滴尖嘴)
  if (x >= 39.5 && x <= 45) {
    const t = (x - 39.5) / 5.5;
    const halfw = 1.2 + 2.0 * (1 - t);
    if (Math.abs(y - 24) <= halfw) return true;
  }
  // 身体锥形: x 11-28, 中心线 y=24, 半宽从 6.5(右) 线性减到 1.5(左)
  if (x >= 11 && x <= 28) {
    const t = (28 - x) / 17;                                // 0(右) ~ 1(左)
    const halfw = 1.5 + 5 * t;
    if (Math.abs(y - 24) <= halfw) return true;
  }
  // 尾巴: 分叉燕尾 (尾柄 + 上下两片尾叶, 上叶大下叶小, 上扬姿态)
  if (distToSeg(x,y, 12,24, 7,24, 2.0) <= 2.0) return true;      // 尾柄: 身体左端水平向左
  if (distToSeg(x,y, 7,24, 4,18, 2.4) <= 2.4) return true;       // 上尾叶: 向左上展开 (大)
  if (distToSeg(x,y, 4,18, 2,13, 1.8) <= 1.8) return true;       // 上叶端: 圆润收尖
  if (distToSeg(x,y, 7,24, 4.5,30, 1.8) <= 1.8) return true;     // 下尾叶: 向左下展开 (小)
  if (distToSeg(x,y, 4.5,30, 3,33, 1.4) <= 1.4) return true;     // 下叶端
  return false;
}

// F. DeepSeek 官方风格镜像: 头朝左, 尾巴向右上扬 (供用户对比方向)
const icon_whale_f = (x, y) => icon_whale_e(48 - x, y);

// 眼睛点: 叠加在鲸鱼头部的小圆 (r 2.5), 显示层用 COLOR_TEXT 染色成白色眼
function icon_eye(x, y) {
  return circle(x, y, 24, 24, 2.5);
}

// ========== 彩色鲸鱼 (LV_IMG_CF_TRUE_COLOR_ALPHA, 真彩色位图) ==========
// DeepSeek 官方配色: 蓝色渐变 (头部亮蓝 → 尾巴深蓝) + 白色眼睛。
// 与单色剪影不同, 位图自带颜色, 显示时不用 recolor 染色。

// 彩色 map: 返回 {r,g,b} (该点颜色) 或 null (透明)。坐标 = whale_f (头朝左)。
function icon_whale_f_color(x, y) {
  // 造型判定 (与 icon_whale_f 一致: e 镜像, 头在左 x≈15, 尾在右 x≈44)
  const hit =
    circle(x, y, 15, 24, 8.5) ||                                    // 头部主体: 大圆
    (x >= 3 && x <= 8.5 && Math.abs(y - 24) <= 1.2 + 2.0 * (1 - (8.5 - x) / 5.5)) ||  // 吻部(左前端圆润钝嘴)
    (x >= 20 && x <= 37 && Math.abs(y - 24) <= 1.5 + 5 * ((x - 20) / 17)) ||  // 身体锥形
    distToSeg(x,y, 36,24, 41,24) <= 2.0 ||                          // 尾柄
    distToSeg(x,y, 41,24, 44,18) <= 2.4 ||                          // 上尾叶
    distToSeg(x,y, 44,18, 46,13) <= 1.8 ||                          // 上叶端
    distToSeg(x,y, 41,24, 43.5,30) <= 1.8 ||                        // 下尾叶
    distToSeg(x,y, 43.5,30, 45,33) <= 1.4;                          // 下叶端
  if (!hit) return null;
  // 眼睛: 头部左上方白色圆点 (r 2.2)
  if (Math.hypot(x - 11.5, y - 19) <= 2.2) return { r:255, g:255, b:255 };
  // 蓝色渐变: 头部 (x=15) 亮蓝 #4D6BFE → 尾巴 (x=44) 深蓝 #1E3A8A
  const t = Math.max(0, Math.min(1, (x - 15) / 29));   // 0=头亮 1=尾深
  return {
    r: Math.round(77  - 47 * t),    // 77 → 30
    g: Math.round(207 - 137 * t),   // 207 → 70
    b: Math.round(253 - 93 * t),    // 253 → 160
  };
}

// 真彩色位图生成: 布局随 LV_COLOR_DEPTH 变化 (lv_img_buf.c 约定)
//   depth 16: 每像素 3 字节 [RGB565 lo][RGB565 hi][alpha]
//   depth 32: 每像素 4 字节 [B][G][R][A] (lv_color32 内存序, alpha 即 A 通道)
// 与 toLVGL 相同做 4x4 超采样, 命中子采样的平均颜色 + 命中率 alpha
function toLVGLColor(mapFn, depth) {
  const bytes = [];
  const SS = 4;
  const frac = [0.125, 0.375, 0.625, 0.875];
  for (let row=0; row<SIZE; row++) {
    for (let col=0; col<SIZE; col++) {
      let hits = 0, r=0, g=0, b=0;
      for (let sy=0; sy<SS; sy++) {
        for (let sx=0; sx<SS; sx++) {
          const c = mapFn(col + frac[sx], row + frac[sy]);
          if (c) { hits++; r += c.r; g += c.g; b += c.b; }
        }
      }
      const a = Math.min(255, Math.round(hits * 17));  // alpha 0-255 (16*17=272 需截断)
      if (depth === 32) {
        if (hits === 0) { bytes.push(0, 0, 0, 0); continue; }
        const n = Math.max(1, hits);
        bytes.push(Math.round(b/n), Math.round(g/n), Math.round(r/n), a);  // [B][G][R][A]
      } else {
        if (hits === 0) { bytes.push(0, 0, 0); continue; }
        const n = Math.max(1, hits);
        const r5 = Math.round((r/n) * 31 / 255);
        const g6 = Math.round((g/n) * 63 / 255);
        const b5 = Math.round((b/n) * 31 / 255);
        const v = (r5 << 11) | (g6 << 5) | b5;
        bytes.push(v & 0xFF, (v >> 8) & 0xFF, a);   // [RGB565 lo][hi][alpha]
      }
    }
  }
  return bytes;
}

// ========== 生成 LVGL 4-bit 抗锯齿位图 ==========
// LVGL LV_IMG_CF_ALPHA_4BIT 打包 (lv_img_decoder.c / lv_img_buf.c):
//   每字节 2 个像素, 高 4 位(bit7-4) = 偶数 x 像素, 低 4 位(bit3-0) = 奇数 x 像素
//   每行字节数 = (w+1)>>1
//   4-bit 值 0-15 经 opa_table 映射为透明度 {0,17,34,...,255}, 颜色用 recolor 染色
// 抗锯齿: 4x4 超采样, 统计 16 个子采样点落在图形内的个数 (0-15) 作为 alpha
function toLVGL(mapFn) {
  const bytesPerRow = (SIZE + 1) >> 1;   /* 4-bit: 每字节 2 像素 */
  const bytes = [];
  const SS = 4;                          /* 超采样率 4x4 = 16 点 */
  const frac = [0.125, 0.375, 0.625, 0.875];   /* 子像素偏移, 均匀覆盖像素内 */
  for (let row=0; row<SIZE; row++) {
    for (let cb=0; cb<bytesPerRow; cb++) {
      let hi = 0, lo = 0;                /* 高 4 位=偶像素, 低 4 位=奇像素 */
      for (let p=0; p<2; p++) {
        const x0 = cb*2 + p;             /* 该字节内第 p 个像素 */
        if (x0 >= SIZE) continue;
        let hits = 0;
        for (let sy=0; sy<SS; sy++) {
          for (let sx=0; sx<SS; sx++) {
            const x = x0 + frac[sx];
            const y = row + frac[sy];
            if (mapFn(x, y)) hits++;     /* 子采样点落在图形内 */
          }
        }
        const alpha = Math.min(15, hits); /* 16 点全中=15, 半覆盖=8, 空=0 */
        if (p === 0) hi = alpha;
        else lo = alpha;
      }
      bytes.push((hi << 4) | lo);
    }
  }
  return bytes;
}

const icons = [
  { name:'icon_co2',      map:icon_co2 },
  { name:'icon_light',    map:icon_light },
  { name:'icon_oxygen',   map:icon_oxygen },
  { name:'icon_filter',   map:icon_filter },
  { name:'icon_heater',   map:icon_heater },
  { name:'icon_feeding',  map:icon_feeding },
  { name:'icon_refill',   map:icon_refill },
  { name:'icon_drain',    map:icon_drain },
  { name:'icon_settings', map:icon_settings },
  { name:'icon_tank',     map:icon_tank },
  { name:'icon_whale_a',  map:icon_whale_a },
  { name:'icon_whale_b',  map:icon_whale_b },
  { name:'icon_whale_c',  map:icon_whale_c },
  { name:'icon_whale_d',  map:icon_whale_d },
  { name:'icon_whale_e',  map:icon_whale_e },
  { name:'icon_whale_f',  map:icon_whale_f },
  { name:'icon_eye',      map:icon_eye },
];

let out = `/**
 * lv_icons.c - 鱼缸控制器设备图标 (LVGL 4-bit 抗锯齿位图, ${SIZE}x${SIZE})
 * 由 tools/gen_icons.js 生成, 请勿手改.
 * 显示时用 lv_obj_set_style_img_recolor 按设备主题色染色.
 * gui_icons 用内联初始化 (不能用 const 结构体变量作数组元素初值,
 * 否则 Keil ARMCC (C90) 报 #28 expression must have a constant value).
 */
#include "lvgl.h"

`;
/* 先生成每个图标的 4-bit 字节数组; 彩色鲸鱼按色深生成 16/32 位两版 (条件编译) */
const whaleColor16 = toLVGLColor(icon_whale_f_color, 16);
const whaleColor32 = toLVGLColor(icon_whale_f_color, 32);
for (const ic of icons) {
  const bytes = toLVGL(ic.map);
  out += `static const uint8_t ${ic.name}_map[] = {\n    `;
  bytes.forEach((b,i)=>{
    out += `0x${b.toString(16).padStart(2,'0')},`;
    if ((i+1)%14 === 0) out += '\n    ';
  });
  out += `\n};\n\n`;
}
out += `#if LV_COLOR_DEPTH == 16\nstatic const uint8_t icon_whale_f_color_map[] = {\n    `;
whaleColor16.forEach((b,i)=>{
  out += `0x${b.toString(16).padStart(2,'0')},`;
  if ((i+1)%14 === 0) out += '\n    ';
});
out += `\n};\n#else\nstatic const uint8_t icon_whale_f_color_map[] = {\n    `;
whaleColor32.forEach((b,i)=>{
  out += `0x${b.toString(16).padStart(2,'0')},`;
  if ((i+1)%14 === 0) out += '\n    ';
});
out += `\n};\n#endif\n\n`;
/* 再生成 gui_icons 数组 (内联初始化, 兼容 ARMCC); 末项 = 彩色鲸鱼 */
const colorSize16 = whaleColor16.length, colorSize32 = whaleColor32.length;
out += `const lv_img_dsc_t gui_icons[${icons.length + 1}] = {\n`;
for (const ic of icons) {
  const bytes = toLVGL(ic.map);
  out += `    { .header.cf = LV_IMG_CF_ALPHA_4BIT, .header.always_zero = 0, .header.reserved = 0, .header.w = ${SIZE}, .header.h = ${SIZE}, .data_size = ${bytes.length}, .data = ${ic.name}_map },\n`;
}
out += `#if LV_COLOR_DEPTH == 16\n`;
out += `    { .header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA, .header.always_zero = 0, .header.reserved = 0, .header.w = ${SIZE}, .header.h = ${SIZE}, .data_size = ${colorSize16}, .data = icon_whale_f_color_map },\n`;
out += `#else\n`;
out += `    { .header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA, .header.always_zero = 0, .header.reserved = 0, .header.w = ${SIZE}, .header.h = ${SIZE}, .data_size = ${colorSize32}, .data = icon_whale_f_color_map },\n`;
out += `#endif\n`;
out += `};\n`;
console.log(out);
