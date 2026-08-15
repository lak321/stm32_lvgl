/**
 * @file GUI_App.c - 鱼缸控制器 (128x160 竖屏)
 */
#include "GUI_App.h"
#include "rtc.h"

LV_FONT_DECLARE(my_font_chinese);
extern const lv_img_dsc_t gui_icons[9];   /* 设备图标 (lv_icons.c): CO2/灯/氧/滤/热/喂食/补水/排水/设置 */
extern const lv_img_dsc_t dolphin_logo;   /* 豆包鲸鱼 logo (lv_dolphin.c, TRUE_COLOR_ALPHA 彩色) */

#define COLOR_BG     lv_color_hex(0x1a1a2e)
#define COLOR_CARD   lv_color_hex(0x16213e)
#define COLOR_ACCENT lv_color_hex(0x00d2ff)
#define COLOR_TEXT   lv_color_hex(0xffffff)
#define COLOR_DIM    lv_color_hex(0x8888aa)
#define COLOR_GREEN  lv_color_hex(0x4caf50)
#define COLOR_RED    lv_color_hex(0xf44336)
#define COLOR_ORANGE lv_color_hex(0xff9800)
#define COLOR_PURPLE lv_color_hex(0x9c27b0)   /* 喂食主题色 (区别于绿/橙/青/红/灰) */
#define COLOR_BLUE   lv_color_hex(0x2196f3)   /* 补水主题色 (水/加) */
#define COLOR_TEAL   lv_color_hex(0x009688)   /* 排水主题色 (水/减) */
#define COLOR_BLACK  lv_color_hex(0x000000)   /* 鲸鱼眼睛小黑点 */

/* g_dev 字段顺序与 GUI_App.h 结构体一致: 温度/pH/TDS/水位 + 8 个设备开关 */
gui_device_t g_dev = {26.5f,7.2f,128,80,1,1,0,1,1,0,0,0};
gui_time_t g_time = {2026,6,25,14,28,0,4};

/* 版本号: 每次程序有改动 +0.1 (显示在启动页 V1.x) */
#define GUI_VERSION "V1.1"

static gui_page_t s_page = PAGE_WELCOME;
static lv_timer_t *s_timer = NULL;
static lv_obj_t *scr[5] = {NULL};
static lv_obj_t *lbl_time,*lbl_date,*lbl_wd,*lbl_temp,*lbl_ph;
static lv_obj_t *lbl_tds,*lbl_water,*lbl_light,*lbl_co2,*lbl_oxy,*lbl_filter;
static lv_obj_t *lbl_heater,*lbl_feeder,*lbl_refill,*lbl_drain;   /* 主界面第6-7行设备 */
/* 设备状态标签 (开/关): 与名称标签分离, 固定列对齐 (左列 x=56, 右列 x=122),
 * 避免因名称长度不同导致"开/关"位置参差; 列间距拉开便于阅读 */
static lv_obj_t *lbl_light_sta,*lbl_co2_sta,*lbl_oxy_sta,*lbl_filter_sta;
static lv_obj_t *lbl_heater_sta,*lbl_feeder_sta,*lbl_refill_sta,*lbl_drain_sta;
static lv_obj_t *bar[4],*bar_prog,*lbl_count,*svr_time,*svr_info;

/* 图标翻页: tileview + 每页状态标签
 * 索引: 0=CO2 1=灯 2=氧 3=滤 4=热 5=喂食 6=补水 7=排水 8=设置 */
static lv_obj_t *tv_main = NULL;
static lv_obj_t *lbl_dev_sta[9];   /* 8设备+设置的开关状态标签 */
static lv_obj_t *img_dev_icon[9];  /* 各页图标对象 (recolor 成设备主题色) */
static lv_obj_t *btn_dev_icon[9];  /* 各页图标按钮 (点击切换背景色) */

/* 时间设置页: 当前正在调节的字段 (0=年,1=月,2=日,3=时,4=分,5=秒) */
static int s_time_field = 0;
static lv_obj_t *lbl_time_val[6] = {NULL};
/* 时间设置页编辑缓冲: 修改先写这里, 点保存才写入 RTC/g_time,
 * 避免 gui_task 每秒 RTC 刷新覆盖正在编辑的值 */
static gui_time_t s_edit_time;

static void page_welcome(void);
static void page_main(void);
static void page_saver(void);
static void page_setting(void);
static void page_time_set(void);
static void on_click(lv_event_t *e);
static void cb_welcome(lv_timer_t *t);
static void cb_saver(lv_timer_t *t);

void gui_switch_to(gui_page_t p)
{
    if(s_timer) { lv_timer_del(s_timer); s_timer=NULL; }
    s_page = p;
    switch(p) {
        case 0: if(!scr[0]) page_welcome(); lv_scr_load(scr[0]); break;
        case 1: if(!scr[1]) page_main(); lv_scr_load(scr[1]);
                s_timer=lv_timer_create(cb_saver,120000,NULL); lv_timer_set_repeat_count(s_timer,1); break;
        case 2: if(!scr[2]) page_saver(); lv_scr_load(scr[2]); break;
        case 3: if(!scr[3]) page_setting(); lv_scr_load(scr[3]); break;
        case 4: if(!scr[4]) page_time_set(); lv_scr_load(scr[4]); break;
    }
}

void gui_app_create(void) { gui_switch_to(PAGE_WELCOME); }

/* ======================= WELCOME ======================= */
static void page_welcome(void)
{
    scr[0]=lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr[0],COLOR_BG,0);
    lv_obj_set_style_border_width(scr[0],0,0);

    /* 豆包鲸鱼 logo (48x48 彩色位图, 蓝白紫渐变+黑眼), 居中偏上 */
    lv_obj_t *lg=lv_img_create(scr[0]);
    lv_img_set_src(lg,&dolphin_logo);
    lv_obj_center(lg);
    lv_obj_align(lg,LV_ALIGN_CENTER,0,-36);   /* 中心 y=28, 覆盖 4-52 */

    /* 标题: logo 下方, 亮白文字 */
    lv_obj_t *t=lv_label_create(scr[0]);
    lv_label_set_text(t,"\xE9\xB1\xBC\xE7\xBC\xB8\xE6\x8E\xA7\xE5\x88\xB6\xE5\x99\xA8");
    lv_obj_set_style_text_color(t,COLOR_TEXT,0);
    lv_obj_set_style_text_font(t,&my_font_chinese,0);
    lv_obj_align(t,LV_ALIGN_CENTER,0,6);      /* 中心 y=70 */

    /* 副标题: 弱化色 */
    lv_obj_t *s=lv_label_create(scr[0]);
    lv_label_set_text(s,"\xE7\xB3\xBB\xE7\xBB\x9F\xE5\x90\xAF\xE5\x8A\xA8\xE4\xB8\xAD");
    lv_obj_set_style_text_color(s,COLOR_DIM,0);
    lv_obj_set_style_text_font(s,&my_font_chinese,0);
    lv_obj_align(s,LV_ALIGN_CENTER,0,22);     /* 中心 y=86 */

    /* 进度条: 5 秒走满 */
    bar_prog=lv_bar_create(scr[0]);
    lv_obj_set_size(bar_prog,100,8);
    lv_obj_align(bar_prog,LV_ALIGN_CENTER,0,36);
    lv_obj_set_style_bg_color(bar_prog,COLOR_CARD,0);
    lv_obj_set_style_border_width(bar_prog,0,0);
    lv_obj_set_style_anim_time(bar_prog,4800,0);
    lv_bar_set_range(bar_prog,0,100);
    lv_bar_set_value(bar_prog,100,LV_ANIM_ON);

    lv_obj_t *v=lv_label_create(scr[0]);
    lv_label_set_text(v,GUI_VERSION);
    lv_obj_set_style_text_color(v,COLOR_DIM,0);
    lv_obj_align(v,LV_ALIGN_BOTTOM_MID,0,-6);

    s_timer=lv_timer_create(cb_welcome,5000,NULL);
    lv_timer_set_repeat_count(s_timer,1);
}
static void cb_welcome(lv_timer_t *t) { gui_switch_to(PAGE_MAIN); }

/* ======================= MAIN =======================
 * tileview: 横向左右滑动
 *   tile 0: 数据总览页 (时间/温度/pH/TDS/水位/设备状态)
 *   tile 1-5: 设备图标页 (二氧化碳/鱼缸灯/氧气泵/鱼缸过滤/鱼缸加热)
 *   tile 6: 设置图标页
 */

/* 创建单个设备图标页
 * tile_col: tile 列号 (1-6)
 * icon_idx: gui_icons 索引 (0-5)
 * theme: 设备主题色 (图标彩色)
 * tag: 点击事件参数 */
static lv_obj_t *page_icon_tile(uint8_t tile_col, uint8_t icon_idx, const char *name,
                                lv_color_t theme, intptr_t tag)
{
    lv_obj_t *tile = lv_tileview_add_tile(tv_main, tile_col, 0, LV_DIR_HOR);
    lv_obj_set_style_bg_color(tile, COLOR_BG, 0);
    lv_obj_set_style_border_width(tile, 0, 0);

    /* 大图标按钮 (圆形) */
    lv_obj_t *btn = lv_btn_create(tile);
    lv_obj_set_size(btn, 60, 60);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, -15);
    lv_obj_set_style_bg_color(btn, COLOR_CARD, 0);
    lv_obj_set_style_border_width(btn, 0, 0);
    lv_obj_set_style_radius(btn, 30, 0);   /* 圆形 */
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(btn, on_click, LV_EVENT_CLICKED, (void*)tag);
    btn_dev_icon[tile_col-1] = btn;   /* 保存按钮, 供开关背景变色 */

    /* 图标位图 (48x48, 1-bit), 用设备主题色 recolor → 彩色图标 */
    lv_obj_t *ic = lv_img_create(btn);
    lv_img_set_src(ic, &gui_icons[icon_idx]);
    lv_obj_center(ic);
    lv_obj_set_style_img_recolor(ic, theme, 0);
    lv_obj_set_style_img_recolor_opa(ic, LV_OPA_COVER, 0);
    img_dev_icon[tile_col-1] = ic;   /* 保存, 供开关状态变色 */

    /* 名称 */
    lv_obj_t *nm = lv_label_create(tile);
    lv_label_set_text(nm, name);
    lv_obj_set_style_text_color(nm, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(nm, &my_font_chinese, 0);
    lv_obj_align(nm, LV_ALIGN_CENTER, 0, 32);

    /* 开关状态 (必须先清空文本: LVGL 8.3 label 默认文本是 "Text",
     * 设置 tile (索引5) 不会被 gui_update_main 刷新, 不清空会一直显示 "Text") */
    lbl_dev_sta[tile_col-1] = lv_label_create(tile);
    lv_label_set_text(lbl_dev_sta[tile_col-1], "");
    lv_obj_set_style_text_color(lbl_dev_sta[tile_col-1], COLOR_GREEN, 0);
    lv_obj_set_style_text_font(lbl_dev_sta[tile_col-1], &my_font_chinese, 0);  /* 中文"已开启/已关闭" */
    lv_obj_align(lbl_dev_sta[tile_col-1], LV_ALIGN_CENTER, 0, 52);

    return tile;
}

static void page_main(void)
{
    scr[1]=lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr[1],COLOR_BG,0);
    lv_obj_set_style_border_width(scr[1],0,0);

    tv_main = lv_tileview_create(scr[1]);
    lv_obj_set_size(tv_main, 160, 128);
    lv_obj_set_pos(tv_main, 0, 0);
    lv_obj_set_scroll_dir(tv_main, LV_DIR_HOR);
    lv_obj_set_scrollbar_mode(tv_main, LV_SCROLLBAR_MODE_OFF);  /* 取消底部指示条 */

    /* ===== tile 0: 数据总览页 ===== */
    lv_obj_t *t0 = lv_tileview_add_tile(tv_main, 0, 0, LV_DIR_HOR);
    lv_obj_set_style_bg_color(t0, COLOR_BG, 0);
    lv_obj_set_style_border_width(t0, 0, 0);

    /* 第1行: 日期 | 星期 | 时间 (三标签分色, 间距拉开)
     *   lbl_date "2026-08-14" 14px 白 (宽≈72, 至 x≈77)
     *   lbl_wd   "五"         14px 青 (宽≈14, x=86..100)
     *   lbl_time "14:28:00"   12px 橙 (宽≈46, x=110..156)
     * 两端留 9~10px 间距, 160px 屏宽放下 */
    lbl_date=lv_label_create(t0);   lv_obj_set_style_text_color(lbl_date,COLOR_TEXT,0);
    lv_obj_set_style_text_font(lbl_date,&my_font_chinese,0);   /* 含 ASCII 数字 */
    lv_obj_set_pos(lbl_date,5,4);
    lbl_wd=lv_label_create(t0);     lv_obj_set_style_text_color(lbl_wd,COLOR_ACCENT,0);
    lv_obj_set_style_text_font(lbl_wd,&my_font_chinese,0);
    lv_obj_set_pos(lbl_wd,86,4);
    lbl_time=lv_label_create(t0);   lv_obj_set_style_text_color(lbl_time,COLOR_ORANGE,0);
    lv_obj_set_style_text_font(lbl_time,&lv_font_montserrat_12,0);
    lv_obj_set_pos(lbl_time,108,5);   /* y+1 对齐 14px 中文基线 */

    /* 主界面共 7 行 (行距 18px, 容纳全部 8 设备):
     *   1 y=4   日期 星期 时间
     *   2 y=22  温度 pH
     *   3 y=40  TDS 水位
     *   4 y=58  鱼缸灯 CO2
     *   5 y=76  氧气泵 过滤
     *   6 y=94  加热 喂食
     *   7 y=112 补水 排水
     * 左列 x=5, 右列 x=82; 设备行用短名 (≤4字) 保证不重叠 */
    /* 第2行: 温度 + pH */
    lbl_temp=lv_label_create(t0);   lv_obj_set_style_text_color(lbl_temp,COLOR_ORANGE,0);
    lv_obj_set_style_text_font(lbl_temp,&lv_font_montserrat_14,0);
    lv_obj_set_pos(lbl_temp,5,22);
    lbl_ph=lv_label_create(t0);     lv_obj_set_style_text_color(lbl_ph,COLOR_ACCENT,0);
    lv_obj_set_style_text_font(lbl_ph,&lv_font_montserrat_14,0);
    lv_obj_set_pos(lbl_ph,82,22);

    /* 第3行: TDS + 水位 */
    lbl_tds=lv_label_create(t0);    lv_obj_set_style_text_color(lbl_tds,COLOR_TEXT,0);
    lv_obj_set_style_text_font(lbl_tds,&lv_font_montserrat_14,0);
    lv_obj_set_pos(lbl_tds,5,40);
    lbl_water=lv_label_create(t0);  lv_obj_set_style_text_color(lbl_water,COLOR_TEXT,0);
    lv_obj_set_style_text_font(lbl_water,&my_font_chinese,0);   /* 含中文"水位" */
    lv_obj_set_pos(lbl_water,82,40);

    /* 设备行 (第4-7行): 名称固定左对齐, 状态(开/关)固定列对齐
     * 左列: 名称 x=5, 状态 x=56; 右列: 名称 x=82, 状态 x=122
     * 状态用独立标签, 保证所有行的"开/关"在同一竖直列 */
    /* 第4行: 鱼缸灯 + CO2 */
    lbl_light=lv_label_create(t0);  lv_label_set_text(lbl_light,"\xE9\xB1\xBC\xE7\xBC\xB8\xE7\x81\xAF");
    lv_obj_set_style_text_color(lbl_light,COLOR_TEXT,0);
    lv_obj_set_style_text_font(lbl_light,&my_font_chinese,0);
    lv_obj_set_pos(lbl_light,5,58);
    lbl_light_sta=lv_label_create(t0);
    lv_obj_set_style_text_font(lbl_light_sta,&my_font_chinese,0);
    lv_obj_set_pos(lbl_light_sta,56,58);
    lbl_co2=lv_label_create(t0);    lv_label_set_text(lbl_co2,"CO2");
    lv_obj_set_style_text_color(lbl_co2,COLOR_TEXT,0);
    lv_obj_set_style_text_font(lbl_co2,&my_font_chinese,0);
    lv_obj_set_pos(lbl_co2,82,58);
    lbl_co2_sta=lv_label_create(t0);
    lv_obj_set_style_text_font(lbl_co2_sta,&my_font_chinese,0);
    lv_obj_set_pos(lbl_co2_sta,122,58);

    /* 第5行: 氧气泵 + 过滤 */
    lbl_oxy=lv_label_create(t0);    lv_label_set_text(lbl_oxy,"\xE6\xB0\xA7\xE6\xB0\x94\xE6\xB3\xB5");
    lv_obj_set_style_text_color(lbl_oxy,COLOR_TEXT,0);
    lv_obj_set_style_text_font(lbl_oxy,&my_font_chinese,0);
    lv_obj_set_pos(lbl_oxy,5,76);
    lbl_oxy_sta=lv_label_create(t0);
    lv_obj_set_style_text_font(lbl_oxy_sta,&my_font_chinese,0);
    lv_obj_set_pos(lbl_oxy_sta,56,76);
    lbl_filter=lv_label_create(t0); lv_label_set_text(lbl_filter,"\xE8\xBF\x87\xE6\xBB\xA4");
    lv_obj_set_style_text_color(lbl_filter,COLOR_TEXT,0);
    lv_obj_set_style_text_font(lbl_filter,&my_font_chinese,0);
    lv_obj_set_pos(lbl_filter,82,76);
    lbl_filter_sta=lv_label_create(t0);
    lv_obj_set_style_text_font(lbl_filter_sta,&my_font_chinese,0);
    lv_obj_set_pos(lbl_filter_sta,122,76);

    /* 第6行: 加热 + 喂食 */
    lbl_heater=lv_label_create(t0); lv_label_set_text(lbl_heater,"\xE5\x8A\xA0\xE7\x83\xAD");
    lv_obj_set_style_text_color(lbl_heater,COLOR_TEXT,0);
    lv_obj_set_style_text_font(lbl_heater,&my_font_chinese,0);
    lv_obj_set_pos(lbl_heater,5,94);
    lbl_heater_sta=lv_label_create(t0);
    lv_obj_set_style_text_font(lbl_heater_sta,&my_font_chinese,0);
    lv_obj_set_pos(lbl_heater_sta,56,94);
    lbl_feeder=lv_label_create(t0); lv_label_set_text(lbl_feeder,"\xE5\x96\x82\xE9\xA3\x9F");
    lv_obj_set_style_text_color(lbl_feeder,COLOR_TEXT,0);
    lv_obj_set_style_text_font(lbl_feeder,&my_font_chinese,0);
    lv_obj_set_pos(lbl_feeder,82,94);
    lbl_feeder_sta=lv_label_create(t0);
    lv_obj_set_style_text_font(lbl_feeder_sta,&my_font_chinese,0);
    lv_obj_set_pos(lbl_feeder_sta,122,94);

    /* 第7行: 补水 + 排水 */
    lbl_refill=lv_label_create(t0); lv_label_set_text(lbl_refill,"\xE8\xA1\xA5\xE6\xB0\xB4");
    lv_obj_set_style_text_color(lbl_refill,COLOR_TEXT,0);
    lv_obj_set_style_text_font(lbl_refill,&my_font_chinese,0);
    lv_obj_set_pos(lbl_refill,5,112);
    lbl_refill_sta=lv_label_create(t0);
    lv_obj_set_style_text_font(lbl_refill_sta,&my_font_chinese,0);
    lv_obj_set_pos(lbl_refill_sta,56,112);
    lbl_drain=lv_label_create(t0);  lv_label_set_text(lbl_drain,"\xE6\x8E\x92\xE6\xB0\xB4");
    lv_obj_set_style_text_color(lbl_drain,COLOR_TEXT,0);
    lv_obj_set_style_text_font(lbl_drain,&my_font_chinese,0);
    lv_obj_set_pos(lbl_drain,82,112);
    lbl_drain_sta=lv_label_create(t0);
    lv_obj_set_style_text_font(lbl_drain_sta,&my_font_chinese,0);
    lv_obj_set_pos(lbl_drain_sta,122,112);

    /* ===== tile 1-8: 设备图标页 (各自主题色) ===== */
    page_icon_tile(1, 0, "\xE4\xBA\x8C\xE6\xB0\xA7\xE5\x8C\x96\xE7\xA2\xB3", COLOR_GREEN, 1);   /* 二氧化碳 */
    page_icon_tile(2, 1, "\xE9\xB1\xBC\xE7\xBC\xB8\xE7\x81\xAF",             COLOR_ORANGE, 2);   /* 鱼缸灯 */
    page_icon_tile(3, 2, "\xE6\xB0\xA7\xE6\xB0\x94\xE6\xB3\xB5",             COLOR_ACCENT, 3);   /* 氧气泵 */
    page_icon_tile(4, 3, "\xE9\xB1\xBC\xE7\xBC\xB8\xE8\xBF\x87\xE6\xBB\xA4", COLOR_ACCENT, 4);   /* 鱼缸过滤 */
    page_icon_tile(5, 4, "\xE9\xB1\xBC\xE7\xBC\xB8\xE5\x8A\xA0\xE7\x83\xAD", COLOR_RED, 5);     /* 鱼缸加热 */
    page_icon_tile(6, 5, "\xE5\x96\x82\xE9\xA3\x9F",                         COLOR_PURPLE, 6);   /* 喂食 */
    page_icon_tile(7, 6, "\xE8\xA1\xA5\xE6\xB0\xB4",                         COLOR_BLUE, 7);     /* 补水 */
    page_icon_tile(8, 7, "\xE6\x8E\x92\xE6\xB0\xB4",                         COLOR_TEAL, 8);     /* 排水 */

    /* ===== tile 9: 设置图标页 (灰色) ===== */
    page_icon_tile(9, 8, "\xE8\xAE\xBE\xE7\xBD\xAE", COLOR_DIM, 99);

    /* 初始赋值 */
    gui_update_main();
}

/* 更新主界面各数据 (gui_task 每秒调用) */
void gui_update_main(void)
{
    char buf[24];

    /* 星期映射: weekday 1~7 对应 一~日 (rtc.c 的 rtc_weekday 返回 1=周一...7=周日)。
     * wd 数组下标 1-7 各放一个汉字 (UTF-8 转义), 下标 0 留空做越界保护。 */
    static const char *wd[] = { "", "\xE4\xB8\x80","\xE4\xBA\x8C","\xE4\xB8\x89","\xE5\x9B\x9B",
                                    "\xE4\xBA\x94","\xE5\x85\xAD","\xE6\x97\xA5" };
    /* 星期越界时兜底为 周一, 避免数组越界 */
    uint8_t wd_i = (g_time.weekday>=1 && g_time.weekday<=7) ? g_time.weekday : 1;
    /* 第一行三标签分色刷新:
     *   lbl_date 日期 "2026-08-14"  白 (中文字库, 含 ASCII 数字)
     *   lbl_wd   星期单字 "五"      青 (COLOR_ACCENT)
     *   lbl_time 时分秒 "23:05:59"  橙 (montserrat_12) */
    if(lbl_date){ lv_snprintf(buf,sizeof(buf),"%04d-%02d-%02d",
                              g_time.year,g_time.month,g_time.day);
                  lv_label_set_text(lbl_date,buf); }
    if(lbl_wd){   lv_label_set_text(lbl_wd, wd[wd_i]); }   /* 星期单字: 一~日 */
    if(lbl_time){ lv_snprintf(buf,sizeof(buf),"%02d:%02d:%02d",g_time.hour,g_time.min,g_time.sec);
                  lv_label_set_text(lbl_time,buf); }
    if(lbl_temp){ lv_snprintf(buf,sizeof(buf),"%.1f\xC2\xB0\x43",g_dev.temperature); /* °C */
                  lv_label_set_text(lbl_temp,buf); }
    if(lbl_ph){ lv_snprintf(buf,sizeof(buf),"pH %.1f",g_dev.ph_value); lv_label_set_text(lbl_ph,buf); }
    if(lbl_tds){ lv_snprintf(buf,sizeof(buf),"TDS %u",(unsigned)g_dev.tds_value); lv_label_set_text(lbl_tds,buf); }
    if(lbl_water){ lv_snprintf(buf,sizeof(buf),"\xE6\xB0\xB4\xE4\xBD\x8D %u%%",(unsigned)g_dev.water_level);
                   lv_label_set_text(lbl_water,buf); }

    /* 主界面设备状态 (名称标签固定, 只更新状态标签 开绿/关红) */
    if(lbl_light_sta){ lv_label_set_text(lbl_light_sta, g_dev.light?"\xE5\xBC\x80":"\xE5\x85\xB3");
                       lv_obj_set_style_text_color(lbl_light_sta,g_dev.light?COLOR_GREEN:COLOR_RED,0); }
    if(lbl_co2_sta){ lv_label_set_text(lbl_co2_sta, g_dev.co2?"\xE5\xBC\x80":"\xE5\x85\xB3");
                     lv_obj_set_style_text_color(lbl_co2_sta,g_dev.co2?COLOR_GREEN:COLOR_RED,0); }
    if(lbl_oxy_sta){ lv_label_set_text(lbl_oxy_sta, g_dev.oxygen_pump?"\xE5\xBC\x80":"\xE5\x85\xB3");
                     lv_obj_set_style_text_color(lbl_oxy_sta,g_dev.oxygen_pump?COLOR_GREEN:COLOR_RED,0); }
    if(lbl_filter_sta){ lv_label_set_text(lbl_filter_sta, g_dev.filter_pump?"\xE5\xBC\x80":"\xE5\x85\xB3");
                        lv_obj_set_style_text_color(lbl_filter_sta,g_dev.filter_pump?COLOR_GREEN:COLOR_RED,0); }
    if(lbl_heater_sta){ lv_label_set_text(lbl_heater_sta, g_dev.heater?"\xE5\xBC\x80":"\xE5\x85\xB3");
                        lv_obj_set_style_text_color(lbl_heater_sta,g_dev.heater?COLOR_GREEN:COLOR_RED,0); }
    if(lbl_feeder_sta){ lv_label_set_text(lbl_feeder_sta, g_dev.feeder?"\xE5\xBC\x80":"\xE5\x85\xB3");
                        lv_obj_set_style_text_color(lbl_feeder_sta,g_dev.feeder?COLOR_GREEN:COLOR_RED,0); }
    if(lbl_refill_sta){ lv_label_set_text(lbl_refill_sta, g_dev.water_refill?"\xE5\xBC\x80":"\xE5\x85\xB3");
                        lv_obj_set_style_text_color(lbl_refill_sta,g_dev.water_refill?COLOR_GREEN:COLOR_RED,0); }
    if(lbl_drain_sta){ lv_label_set_text(lbl_drain_sta, g_dev.water_drain?"\xE5\xBC\x80":"\xE5\x85\xB3");
                       lv_obj_set_style_text_color(lbl_drain_sta,g_dev.water_drain?COLOR_GREEN:COLOR_RED,0); }

    /* 图标页设备开关状态 (文字开绿/关红, 按钮背景开=主题色亮底/关=深卡片)
     * 索引与 page_icon_tile 的 tile 顺序一致: CO2/灯/氧/滤/热/喂食/补水/排水 */
    static const uint8_t *sta_val[8] = {&g_dev.co2,&g_dev.light,&g_dev.oxygen_pump,
                                        &g_dev.filter_pump,&g_dev.heater,&g_dev.feeder,
                                        &g_dev.water_refill,&g_dev.water_drain};
    /* 各设备主题色: CO2绿/灯橙/泵青/滤青/加热红/喂食紫/补水蓝/排水青绿 */
    lv_color_t theme[8];
    theme[0]=COLOR_GREEN; theme[1]=COLOR_ORANGE; theme[2]=COLOR_ACCENT; theme[3]=COLOR_ACCENT;
    theme[4]=COLOR_RED;   theme[5]=COLOR_PURPLE; theme[6]=COLOR_BLUE;   theme[7]=COLOR_TEAL;
    for(int i=0;i<8;i++){
        if(lbl_dev_sta[i]){
            lv_label_set_text(lbl_dev_sta[i], *sta_val[i] ? "\xE5\xB7\xB2\xE5\xBC\x80\xE5\x90\xAF" : "\xE5\xB7\xB2\xE5\x85\xB3\xE9\x97\xAD");
            lv_obj_set_style_text_color(lbl_dev_sta[i], *sta_val[i]?COLOR_GREEN:COLOR_RED,0);
        }
        if(btn_dev_icon[i]){
            /* 开: 背景=主题色, 图标=白色; 关: 背景=深卡片, 图标=主题色 */
            lv_obj_set_style_bg_color(btn_dev_icon[i], *sta_val[i] ? theme[i] : COLOR_CARD, 0);
        }
        if(img_dev_icon[i]){
            lv_obj_set_style_img_recolor(img_dev_icon[i], *sta_val[i] ? COLOR_TEXT : theme[i], 0);
        }
    }
}

/* ======================= SCREENSAVER ======================= */
static void page_saver(void)
{
    scr[2]=lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr[2],lv_color_hex(0x0d0d1a),0);
    lv_obj_set_style_border_width(scr[2],0,0);
    lv_obj_add_event_cb(scr[2],on_click,LV_EVENT_CLICKED,NULL);

    svr_time=lv_label_create(scr[2]);
    lv_obj_set_style_text_color(svr_time,COLOR_TEXT,0);
    lv_obj_set_style_text_font(svr_time,&lv_font_montserrat_16,0);
    lv_obj_align(svr_time,LV_ALIGN_CENTER,0,-20);

    svr_info=lv_label_create(scr[2]);
    lv_obj_set_style_text_color(svr_info,COLOR_DIM,0);
    lv_obj_align(svr_info,LV_ALIGN_CENTER,0,10);

    char b[24];
    lv_snprintf(b,sizeof(b),"%02d:%02d",g_time.hour,g_time.min); lv_label_set_text(svr_time,b);
    lv_snprintf(b,sizeof(b),"%.1fC  pH %.1f",g_dev.temperature,g_dev.ph_value); lv_label_set_text(svr_info,b);
}

/* ======================= SETTINGS ======================= */
static void page_setting(void)
{
    scr[3]=lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr[3],COLOR_BG,0);
    lv_obj_set_style_border_width(scr[3],0,0);

    lv_obj_t *b=lv_label_create(scr[3]); lv_label_set_text(b,"<  \xE8\xBF\x94\xE5\x9B\x9E");
    lv_obj_set_style_text_color(b,COLOR_ACCENT,0);
    lv_obj_set_style_text_font(b,&my_font_chinese,0);
    lv_obj_align(b,LV_ALIGN_TOP_LEFT,5,5);
    lv_obj_add_flag(b,LV_OBJ_FLAG_CLICKABLE);   /* label 默认不可点击, 必须显式加 CLICKABLE 才能收到点击 */
    lv_obj_add_event_cb(b,on_click,LV_EVENT_CLICKED,NULL);

    lv_obj_t *t=lv_label_create(scr[3]); lv_label_set_text(t,"\xE8\xAE\xBE\xE7\xBD\xAE");
    lv_obj_set_style_text_color(t,COLOR_TEXT,0);
    lv_obj_set_style_text_font(t,&my_font_chinese,0);
    lv_obj_align(t,LV_ALIGN_TOP_MID,0,5);

    /* 设置列表 (tag: 10=设置时间, 11-18=8个设备开关, 19-20=报警阈值占位)
     * 列表可滚动, 11 项超出可视区可上下滑动 */
    static const char *mi[]={
        "\xE8\xAE\xBE\xE7\xBD\xAE\xE6\x97\xB6\xE9\x97\xB4",   /* 10 设置时间 */
        "\xE9\xB1\xBC\xE7\xBC\xB8\xE7\x81\xAF","CO2",          /* 11 灯 12 CO2 */
        "\xE6\xB0\xA7\xE6\xB0\x94\xE6\xB3\xB5",                /* 13 氧气泵 */
        "\xE8\xBF\x87\xE6\xBB\xA4\xE6\xB3\xB5",                /* 14 过滤泵 */
        "\xE9\xB1\xBC\xE7\xBC\xB8\xE5\x8A\xA0\xE7\x83\xAD",    /* 15 鱼缸加热 */
        "\xE5\x96\x82\xE9\xA3\x9F",                            /* 16 喂食 */
        "\xE8\xA1\xA5\xE6\xB0\xB4",                            /* 17 补水 */
        "\xE6\x8E\x92\xE6\xB0\xB4",                            /* 18 排水 */
        "\xE6\xB8\xA9\xE5\xBA\xA6\xE6\x8A\xA5\xE8\xAD\xA6",    /* 19 温度报警 (占位) */
        "pH\xE6\x8A\xA5\xE8\xAD\xA6"                           /* 20 pH报警 (占位) */
    };
    lv_obj_t *ls=lv_list_create(scr[3]);
    lv_obj_set_size(ls,118,128);
    lv_obj_align(ls,LV_ALIGN_TOP_MID,0,20);
    lv_obj_set_style_bg_color(ls,COLOR_CARD,0);
    lv_obj_set_style_border_width(ls,0,0);
    lv_obj_set_style_radius(ls,4,0);
    for(unsigned i=0;i<11;i++){
        lv_obj_t *btn=lv_list_add_btn(ls,NULL,mi[i]);
        lv_obj_set_style_text_color(btn,COLOR_TEXT,0);
        lv_obj_set_style_text_font(btn,&my_font_chinese,0);
        lv_obj_set_style_bg_color(btn,lv_color_hex(0x1e1e3a),0);
        lv_obj_add_event_cb(btn,on_click,LV_EVENT_CLICKED,(void*)(intptr_t)(10+i));
    }
}

/* ======================= TIME SETTING ======================= */
static void on_time_set_click(intptr_t tag);

/* 刷新时间设置页字段显示 (读取编辑缓冲 s_edit_time) */
static void time_set_refresh(void)
{
    char buf[8];
    uint16_t v[6];
    v[0]=s_edit_time.year; v[1]=s_edit_time.month; v[2]=s_edit_time.day;
    v[3]=s_edit_time.hour; v[4]=s_edit_time.min;   v[5]=s_edit_time.sec;

    for(int i=0;i<6;i++){
        if(!lbl_time_val[i]) continue;
        lv_snprintf(buf,sizeof(buf),"%02d",v[i]);
        lv_label_set_text(lbl_time_val[i],buf);
        /* 高亮当前调节字段 */
        lv_obj_set_style_text_color(lbl_time_val[i],
            (i==s_time_field)?COLOR_ACCENT:COLOR_TEXT,0);
    }
}

/* 时间设置页: 顶部返回 + 6字段 + 加减/切换按钮 */
static void page_time_set(void)
{
    /* 初始化编辑缓冲为当前时间 (进入页面时快照) */
    s_edit_time = g_time;
    s_time_field = 0;

    scr[4]=lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr[4],COLOR_BG,0);
    lv_obj_set_style_border_width(scr[4],0,0);

    lv_obj_t *b=lv_label_create(scr[4]); lv_label_set_text(b,"<  \xE8\xBF\x94\xE5\x9B\x9E");
    lv_obj_set_style_text_color(b,COLOR_ACCENT,0);
    lv_obj_set_style_text_font(b,&my_font_chinese,0);
    lv_obj_align(b,LV_ALIGN_TOP_LEFT,5,5);
    lv_obj_add_flag(b,LV_OBJ_FLAG_CLICKABLE);   /* label 默认不可点击, 必须显式加 CLICKABLE */
    lv_obj_add_event_cb(b,on_click,LV_EVENT_CLICKED,(void*)(intptr_t)100);

    lv_obj_t *t=lv_label_create(scr[4]); lv_label_set_text(t,"\xE8\xAE\xBE\xE7\xBD\xAE\xE6\x97\xB6\xE9\x97\xB4");
    lv_obj_set_style_text_color(t,COLOR_TEXT,0);
    lv_obj_set_style_text_font(t,&my_font_chinese,0);
    lv_obj_align(t,LV_ALIGN_TOP_MID,0,5);

    static const char *nm[]={"\xE5\xB9\xB4","\xE6\x9C\x88","\xE6\x97\xA5",
                             "\xE6\x97\xB6","\xE5\x88\x86","\xE7\xA7\x92"};

    /* 6 个字段, 2列 x 3行, 压缩到 128 高度内 */
    for(int i=0;i<6;i++){
        int col=i/3, row=i%3;          /* 左列: 年月日, 右列: 时分秒 */
        int x=col*70+10, y=row*22+32;

        lv_obj_t *c=lv_label_create(scr[4]);
        lv_label_set_text(c,nm[i]);
        lv_obj_set_style_text_color(c,COLOR_DIM,0);
        lv_obj_set_style_text_font(c,&my_font_chinese,0);
        lv_obj_set_pos(c,x, y);

        lbl_time_val[i]=lv_label_create(scr[4]);
        lv_obj_set_style_text_color(lbl_time_val[i],COLOR_TEXT,0);
        lv_obj_set_style_text_font(lbl_time_val[i],&lv_font_montserrat_14,0);
        lv_obj_set_pos(lbl_time_val[i],x+28, y);
    }

    /* 按钮行 (加大按钮, 避免触摸误触):
     * [下一项] [ + ] [ - ] [保存] 占满一行 */
    lv_obj_t *btn;
    btn=lv_btn_create(scr[4]); lv_obj_set_size(btn,46,24); lv_obj_set_pos(btn,2,101);
    lv_obj_set_style_bg_color(btn,COLOR_CARD,0); lv_obj_set_style_border_width(btn,0,0);
    lv_obj_add_event_cb(btn,on_click,LV_EVENT_CLICKED,(void*)(intptr_t)101);
    lv_obj_t *lb=lv_label_create(btn); lv_label_set_text(lb,"\xE4\xB8\x8B\xE9\xA1\xB9");
    lv_obj_set_style_text_font(lb,&my_font_chinese,0); lv_obj_center(lb);

    btn=lv_btn_create(scr[4]); lv_obj_set_size(btn,30,24); lv_obj_set_pos(btn,50,101);
    lv_obj_set_style_bg_color(btn,COLOR_GREEN,0); lv_obj_set_style_border_width(btn,0,0);
    lv_obj_add_event_cb(btn,on_click,LV_EVENT_CLICKED,(void*)(intptr_t)102);
    lb=lv_label_create(btn); lv_label_set_text(lb,"+");
    lv_obj_set_style_text_color(lb,COLOR_BG,0); lv_obj_center(lb);

    btn=lv_btn_create(scr[4]); lv_obj_set_size(btn,30,24); lv_obj_set_pos(btn,82,101);
    lv_obj_set_style_bg_color(btn,COLOR_RED,0); lv_obj_set_style_border_width(btn,0,0);
    lv_obj_add_event_cb(btn,on_click,LV_EVENT_CLICKED,(void*)(intptr_t)103);
    lb=lv_label_create(btn); lv_label_set_text(lb,"-");
    lv_obj_set_style_text_color(lb,COLOR_BG,0); lv_obj_center(lb);

    btn=lv_btn_create(scr[4]); lv_obj_set_size(btn,42,24); lv_obj_set_pos(btn,115,101);
    lv_obj_set_style_bg_color(btn,COLOR_ACCENT,0); lv_obj_set_style_border_width(btn,0,0);
    lv_obj_add_event_cb(btn,on_click,LV_EVENT_CLICKED,(void*)(intptr_t)104);
    lb=lv_label_create(btn); lv_label_set_text(lb,"\xE4\xBF\x9D\xE5\xAD\x98");
    lv_obj_set_style_text_font(lb,&my_font_chinese,0);
    lv_obj_set_style_text_color(lb,COLOR_BG,0); lv_obj_center(lb);

    time_set_refresh();
}

/* 时间设置页按钮处理
 * 100: 返回设置页
 * 101: 切换下一个字段
 * 102: 当前字段 +1
 * 103: 当前字段 -1
 * 104: 保存时间到 RTC
 */
static void on_time_set_click(intptr_t tag)
{
    switch(tag){
    case 100: gui_switch_to(PAGE_SETTINGS); break;
    case 101:
        s_time_field=(s_time_field+1)%6;
        time_set_refresh();
        break;
    case 102:
    case 103:
        {
            int d = (tag==102) ? 1 : -1;
            switch(s_time_field){
            case 0: s_edit_time.year   = (s_edit_time.year - 2000 + d + 100) % 100 + 2000; break;
            case 1: s_edit_time.month  = (s_edit_time.month  + d + 11) % 12 + 1; break;
            case 2: s_edit_time.day    = (s_edit_time.day    + d + 30) % 31 + 1; break;
            case 3: s_edit_time.hour   = (s_edit_time.hour   + d + 24) % 24; break;
            case 4: s_edit_time.min    = (s_edit_time.min    + d + 60) % 60; break;
            case 5: s_edit_time.sec    = (s_edit_time.sec    + d + 60) % 60; break;
            }
            time_set_refresh();
        }
        break;
    case 104:
        {
            rtc_time_t t;
            /* 用编辑缓冲写入 RTC */
            t.year=s_edit_time.year; t.month=s_edit_time.month; t.day=s_edit_time.day;
            t.hour=s_edit_time.hour; t.min=s_edit_time.min;   t.sec=s_edit_time.sec;
            t.weekday=s_edit_time.weekday;
            RTC_SetTime(&t);
            /* 回读 RTC, 同步 g_time 与星期字段 */
            if(RTC_GetTime(&t)==0){
                g_time.year=t.year; g_time.month=t.month; g_time.day=t.day;
                g_time.hour=t.hour; g_time.min=t.min;     g_time.sec=t.sec;
                g_time.weekday=t.weekday;
            }
            gui_switch_to(PAGE_SETTINGS);
        }
        break;
    }
}

/* ======================= EVENTS ======================= */
static void on_click(lv_event_t *e)
{
    intptr_t tag=(intptr_t)lv_event_get_user_data(e);
    switch(s_page){
        case 0: gui_switch_to(PAGE_MAIN); break;
        case 1:
            if(tag==99){ gui_switch_to(PAGE_SETTINGS); break; }  /* 设置 */
            if(tag>=1&&tag<=8){  /* 设备开关图标: 1=CO2 2=灯 3=氧气泵 4=过滤 5=加热 6=喂食 7=补水 8=排水 */
                uint8_t *v[]={&g_dev.co2,&g_dev.light,&g_dev.oxygen_pump,&g_dev.filter_pump,
                              &g_dev.heater,&g_dev.feeder,&g_dev.water_refill,&g_dev.water_drain};
                *v[tag-1]=!*v[tag-1];
                gui_update_main();
                break;
            }
            if(s_timer){ lv_timer_del(s_timer); s_timer=NULL; }
            s_timer=lv_timer_create(cb_saver,120000,NULL);
            lv_timer_set_repeat_count(s_timer,1);
            break;
        case 2: gui_switch_to(PAGE_MAIN); break;
        case 3:
            if(tag==10){  /* 设置时间: 强制重建页面, 重新快照当前时间 */
                if(scr[4]) { lv_obj_del(scr[4]); scr[4]=NULL; }
                gui_switch_to(PAGE_TIME_SET);
                break;
            }
            if(tag>=11&&tag<=18){  /* 设备开关: 灯/CO2/氧气泵/过滤泵/加热/喂食/补水/排水 */
                uint8_t *v[]={&g_dev.light,&g_dev.co2,&g_dev.oxygen_pump,&g_dev.filter_pump,
                              &g_dev.heater,&g_dev.feeder,&g_dev.water_refill,&g_dev.water_drain};
                *v[tag-11]=!*v[tag-11];
                gui_update_main();  /* 刷新主界面状态显示 */
                break;
            }
            gui_switch_to(PAGE_MAIN); break;
        case 4: on_time_set_click(tag); break;
    }
}
static void cb_saver(lv_timer_t *t){ if(s_page==1) gui_switch_to(PAGE_SCREENSAVER); }

/* 屏保时间刷新: 由 gui_task 每秒调用 */
void gui_update_time(void)
{
    char buf[24];

    if (svr_time) {
        lv_snprintf(buf, sizeof(buf), "%02d:%02d", g_time.hour, g_time.min);
        lv_label_set_text(svr_time, buf);
    }
    if (svr_info) {
        lv_snprintf(buf, sizeof(buf), "%.1fC  pH %.1f", g_dev.temperature, g_dev.ph_value);
        lv_label_set_text(svr_info, buf);
    }
}
void gui_update_device(void){}
