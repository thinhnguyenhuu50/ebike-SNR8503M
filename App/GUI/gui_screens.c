/**
 * @file    gui_screens.c
 * @brief   Dashboard and max-speed screens (240 x 320 portrait).
 *
 * All widgets are only touched from LVGL timers/events, i.e. inside the GUI
 * task, so no extra locking is needed. Data comes from the thread-safe
 * telemetry/settings/control accessors.
 */
#include <stdio.h>
#include <string.h>

#include "gui_priv.h"
#include "config.h"
#include "app_types.h"
#include "control.h"
#include "esp_link.h"
#include "settings.h"
#include "telemetry.h"

/* -------------------------------------------------------------------------- */
/* Widgets                                                                    */
/* -------------------------------------------------------------------------- */
enum { V_SOURCE, V_DUTY, V_RPM, V_HALL, V_BATT, V_CURR, V_BRAKE, V_LIMIT, V_COUNT };

static lv_obj_t *s_scr_dash;
static lv_obj_t *s_scr_max;

/* dashboard */
static lv_obj_t *s_status_bar;
static lv_obj_t *s_lbl_state;
static lv_obj_t *s_lbl_wifi;
static lv_obj_t *s_lbl_speed;
static lv_obj_t *s_lbl_max;
static lv_obj_t *s_bar_thr;
static lv_obj_t *s_lbl_thr;
static lv_obj_t *s_bar_out;
static lv_obj_t *s_lbl_out;
static lv_obj_t *s_val[V_COUNT];
static lv_obj_t *s_lbl_fault;
static lv_obj_t *s_sw_ext;

/* max speed screen */
static lv_obj_t *s_lbl_max_val;
static lv_obj_t *s_slider;
static lv_obj_t *s_lbl_save;

/* -------------------------------------------------------------------------- */
/* Helpers                                                                    */
/* -------------------------------------------------------------------------- */
static lv_obj_t *make_screen(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, GUI_COL_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_scrollable(scr, false);
    return scr;
}

static lv_obj_t *make_label(lv_obj_t *parent, const lv_font_t *font, lv_color_t color,
                            int32_t x, int32_t y, const char *text)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, color, 0);
    lv_obj_set_pos(l, x, y);
    lv_label_set_text(l, text);
    return l;
}

static lv_obj_t *make_bar(lv_obj_t *parent, int32_t x, int32_t y, lv_color_t color)
{
    lv_obj_t *b = lv_bar_create(parent);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_size(b, 136, 12);
    lv_bar_set_range(b, 0, 1000);
    lv_obj_set_style_bg_color(b, GUI_COL_PANEL, LV_PART_MAIN);
    lv_obj_set_style_bg_color(b, color, LV_PART_INDICATOR);
    lv_obj_set_style_anim_duration(b, 0, 0);
    return b;
}

/**
 * @param repeat  false: cb gets LV_EVENT_CLICKED.
 *                true:  cb gets LV_EVENT_SHORT_CLICKED for a tap and
 *                       LV_EVENT_LONG_PRESSED_REPEAT (every ~100 ms) while held,
 *                       so a long press never adds an extra step on release.
 */
static lv_obj_t *make_button(lv_obj_t *parent, int32_t x, int32_t y, int32_t w, int32_t h,
                             const char *text, const lv_font_t *font, bool repeat,
                             lv_event_cb_t cb, void *user_data)
{
    lv_obj_t *btn = lv_button_create(parent);
    lv_obj_set_pos(btn, x, y);
    lv_obj_set_size(btn, w, h);
    lv_obj_t *l = lv_label_create(btn);
    lv_obj_set_style_text_font(l, font, 0);
    lv_label_set_text(l, text);
    lv_obj_center(l);
    if (repeat) {
        lv_obj_add_event_cb(btn, cb, LV_EVENT_SHORT_CLICKED, user_data);
        lv_obj_add_event_cb(btn, cb, LV_EVENT_LONG_PRESSED_REPEAT, user_data);
    } else {
        lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, user_data);
    }
    return btn;
}

/* -------------------------------------------------------------------------- */
/* Max speed screen                                                           */
/* -------------------------------------------------------------------------- */
static void max_screen_show_value(uint8_t kmh, bool move_slider)
{
    lv_label_set_text_fmt(s_lbl_max_val, "%u", (unsigned)kmh);
    if (move_slider && !lv_obj_has_state(s_slider, LV_STATE_PRESSED)) {
        lv_slider_set_value(s_slider, kmh, LV_ANIM_OFF);
    }
}

static void max_apply(int32_t kmh)
{
    kmh = APP_CLAMP(kmh, (int32_t)CFG_MAX_SPEED_MIN_KMH, (int32_t)CFG_MAX_SPEED_MAX_KMH);
    (void)settings_set_max_speed((uint8_t)kmh, ORIGIN_LCD);
    max_screen_show_value(settings_get_max_speed(), true);
}

static void slider_cb(lv_event_t *e)
{
    lv_obj_t *s = lv_event_get_target_obj(e);
    const int32_t v = lv_slider_get_value(s);
    lv_label_set_text_fmt(s_lbl_max_val, "%d", (int)v);
    (void)settings_set_max_speed((uint8_t)v, ORIGIN_LCD);
}

static void step_cb(lv_event_t *e)
{
    const int32_t step = (int32_t)(intptr_t)lv_event_get_user_data(e);
    max_apply((int32_t)settings_get_max_speed() + step);
}

static void back_cb(lv_event_t *e)
{
    (void)e;
    lv_screen_load(s_scr_dash);
}

static void build_max_screen(void)
{
    s_scr_max = make_screen();

    make_button(s_scr_max, 6, 6, 84, 38, LV_SYMBOL_LEFT " Back", &lv_font_montserrat_14, false,
                back_cb, NULL);
    lv_obj_t *title = make_label(s_scr_max, &lv_font_montserrat_20, GUI_COL_TEXT, 0, 14, "Max speed");
    lv_obj_align(title, LV_ALIGN_TOP_RIGHT, -10, 14);

    s_lbl_max_val = make_label(s_scr_max, &lv_font_montserrat_40, GUI_COL_TEXT, 0, 70, "--");
    lv_obj_align(s_lbl_max_val, LV_ALIGN_TOP_MID, 0, 66);
    lv_obj_t *unit = make_label(s_scr_max, &lv_font_montserrat_14, GUI_COL_MUTED, 0, 0, "km/h");
    lv_obj_align(unit, LV_ALIGN_TOP_MID, 0, 116);

    char txt[8];
    (void)snprintf(txt, sizeof(txt), "%u", (unsigned)CFG_MAX_SPEED_MIN_KMH);
    make_label(s_scr_max, &lv_font_montserrat_12, GUI_COL_MUTED, 10, 172, txt);
    (void)snprintf(txt, sizeof(txt), "%u", (unsigned)CFG_MAX_SPEED_MAX_KMH);
    lv_obj_t *hi = make_label(s_scr_max, &lv_font_montserrat_12, GUI_COL_MUTED, 0, 172, txt);
    lv_obj_align(hi, LV_ALIGN_TOP_RIGHT, -10, 172);

    s_slider = lv_slider_create(s_scr_max);
    lv_obj_set_size(s_slider, 160, 14);
    lv_obj_align(s_slider, LV_ALIGN_TOP_MID, 0, 174);
    lv_slider_set_range(s_slider, CFG_MAX_SPEED_MIN_KMH, CFG_MAX_SPEED_MAX_KMH);
    lv_obj_set_style_anim_duration(s_slider, 0, 0);
    lv_obj_add_event_cb(s_slider, slider_cb, LV_EVENT_VALUE_CHANGED, NULL);

    make_button(s_scr_max, 18, 220, 92, 60, LV_SYMBOL_MINUS, &lv_font_montserrat_20, true,
                step_cb, (void *)(intptr_t)(-(int32_t)CFG_MAX_SPEED_STEP_KMH));
    make_button(s_scr_max, 130, 220, 92, 60, LV_SYMBOL_PLUS, &lv_font_montserrat_20, true,
                step_cb, (void *)(intptr_t)CFG_MAX_SPEED_STEP_KMH);

    s_lbl_save = make_label(s_scr_max, &lv_font_montserrat_12, GUI_COL_MUTED, 0, 0, "");
    lv_obj_align(s_lbl_save, LV_ALIGN_BOTTOM_MID, 0, -12);
}

static void update_max_screen(void)
{
    max_screen_show_value(settings_get_max_speed(), true);
    if (!settings_storage_ok()) {
        lv_label_set_text(s_lbl_save, LV_SYMBOL_WARNING " EEPROM error - not saved");
        lv_obj_set_style_text_color(s_lbl_save, GUI_COL_ERR, 0);
    } else if (settings_save_pending()) {
        lv_label_set_text(s_lbl_save, "Saving...");
        lv_obj_set_style_text_color(s_lbl_save, GUI_COL_WARN, 0);
    } else {
        lv_label_set_text(s_lbl_save, LV_SYMBOL_OK " Saved");
        lv_obj_set_style_text_color(s_lbl_save, GUI_COL_OK, 0);
    }
}

/* -------------------------------------------------------------------------- */
/* Dashboard                                                                  */
/* -------------------------------------------------------------------------- */
static void ext_switch_cb(lv_event_t *e)
{
    lv_obj_t *sw = lv_event_get_target_obj(e);
    const bool ext = lv_obj_has_state(sw, LV_STATE_CHECKED);
    (void)control_request_source(ext ? THR_SRC_EXT : THR_SRC_POT, ORIGIN_LCD, NULL);
}

static void open_max_cb(lv_event_t *e)
{
    (void)e;
    update_max_screen();
    lv_screen_load(s_scr_max);
}

static void build_dashboard(void)
{
    static const char *const keys[V_COUNT] = {
        "Source", "PWM", "Motor", "Hall", "Battery", "Current", "Brake", "Limiter",
    };

    s_scr_dash = make_screen();

    /* status bar */
    s_status_bar = lv_obj_create(s_scr_dash);
    lv_obj_set_pos(s_status_bar, 0, 0);
    lv_obj_set_size(s_status_bar, 240, 28);
    lv_obj_set_style_radius(s_status_bar, 0, 0);
    lv_obj_set_style_border_width(s_status_bar, 0, 0);
    lv_obj_set_style_pad_all(s_status_bar, 0, 0);
    lv_obj_set_style_bg_color(s_status_bar, GUI_COL_PANEL, 0);
    lv_obj_set_scrollable(s_status_bar, false);
    s_lbl_state = make_label(s_status_bar, &lv_font_montserrat_14, GUI_COL_TEXT, 8, 6, "INIT");
    s_lbl_wifi = make_label(s_status_bar, &lv_font_montserrat_12, GUI_COL_MUTED, 0, 0, "");
    lv_obj_align(s_lbl_wifi, LV_ALIGN_RIGHT_MID, -8, 0);

    /* speed */
    s_lbl_speed = make_label(s_scr_dash, &lv_font_montserrat_40, GUI_COL_TEXT, 0, 0, "0.0");
    lv_obj_set_width(s_lbl_speed, 150);
    lv_obj_set_style_text_align(s_lbl_speed, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_pos(s_lbl_speed, 8, 34);
    make_label(s_scr_dash, &lv_font_montserrat_14, GUI_COL_MUTED, 164, 58, "km/h");
    s_lbl_max = make_label(s_scr_dash, &lv_font_montserrat_12, GUI_COL_MUTED, 0, 0, "");
    lv_obj_align(s_lbl_max, LV_ALIGN_TOP_MID, 0, 86);

    /* bars */
    make_label(s_scr_dash, &lv_font_montserrat_12, GUI_COL_MUTED, 8, 110, "THR");
    s_bar_thr = make_bar(s_scr_dash, 42, 112, GUI_COL_ACCENT);
    s_lbl_thr = make_label(s_scr_dash, &lv_font_montserrat_12, GUI_COL_TEXT, 186, 110, "0%");
    make_label(s_scr_dash, &lv_font_montserrat_12, GUI_COL_MUTED, 8, 132, "OUT");
    s_bar_out = make_bar(s_scr_dash, 42, 134, GUI_COL_OK);
    s_lbl_out = make_label(s_scr_dash, &lv_font_montserrat_12, GUI_COL_TEXT, 186, 132, "0%");

    /* 2 x 4 value grid */
    lv_obj_t *grid = lv_obj_create(s_scr_dash);
    lv_obj_set_pos(grid, 4, 154);
    lv_obj_set_size(grid, 232, 92);
    lv_obj_set_style_bg_color(grid, GUI_COL_PANEL, 0);
    lv_obj_set_style_border_width(grid, 0, 0);
    lv_obj_set_style_radius(grid, 6, 0);
    lv_obj_set_style_pad_all(grid, 0, 0);
    lv_obj_set_scrollable(grid, false);
    for (int i = 0; i < V_COUNT; i++) {
        const int32_t col = i % 2;
        const int32_t row = i / 2;
        const int32_t x = 6 + col * 116;
        const int32_t y = 4 + row * 22;
        make_label(grid, &lv_font_montserrat_12, GUI_COL_MUTED, x, y, keys[i]);
        s_val[i] = make_label(grid, &lv_font_montserrat_12, GUI_COL_TEXT, x + 52, y, "--");
    }

    /* fault / hint line */
    s_lbl_fault = make_label(s_scr_dash, &lv_font_montserrat_12, GUI_COL_MUTED, 8, 252, "");
    lv_obj_set_width(s_lbl_fault, 224);
    lv_label_set_long_mode(s_lbl_fault, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);

    /* controls */
    s_sw_ext = lv_switch_create(s_scr_dash);
    lv_obj_set_pos(s_sw_ext, 8, 282);
    lv_obj_set_size(s_sw_ext, 52, 28);
    lv_obj_add_event_cb(s_sw_ext, ext_switch_cb, LV_EVENT_VALUE_CHANGED, NULL);
    make_label(s_scr_dash, &lv_font_montserrat_12, GUI_COL_TEXT, 66, 282, "External");
    make_label(s_scr_dash, &lv_font_montserrat_12, GUI_COL_MUTED, 66, 297, "throttle");

    make_button(s_scr_dash, 140, 276, 94, 40, "Max " LV_SYMBOL_RIGHT, &lv_font_montserrat_14, false,
                open_max_cb, NULL);
}

static lv_color_t state_color(uint8_t st)
{
    switch ((ctrl_state_t)st) {
    case CTRL_ST_DRIVE:     return GUI_COL_OK;
    case CTRL_ST_READY:     return GUI_COL_ACCENT;
    case CTRL_ST_BRAKE:     return GUI_COL_WARN;
    case CTRL_ST_FAULT:     return GUI_COL_ERR;
    case CTRL_ST_WAIT_ZERO: return GUI_COL_WARN;
    default:                return GUI_COL_MUTED;
    }
}

static void update_dashboard(void)
{
    telemetry_t t;
    esp_status_t es;
    char buf[80];

    telemetry_get(&t);
    esp_link_get_status(&es);

    /* status bar */
    lv_label_set_text(s_lbl_state, app_state_name((ctrl_state_t)t.state));
    lv_obj_set_style_text_color(s_lbl_state, state_color(t.state), 0);
    if (es.link_ok) {
        lv_label_set_text_fmt(s_lbl_wifi, LV_SYMBOL_WIFI " %u", (unsigned)es.clients);
        lv_obj_set_style_text_color(s_lbl_wifi, GUI_COL_OK, 0);
    } else {
        lv_label_set_text(s_lbl_wifi, LV_SYMBOL_WIFI " off");
        lv_obj_set_style_text_color(s_lbl_wifi, GUI_COL_MUTED, 0);
    }

    /* speed */
    if (t.speed_valid) {
        lv_label_set_text_fmt(s_lbl_speed, "%u.%u", (unsigned)(t.speed_dkmh / 10U),
                              (unsigned)(t.speed_dkmh % 10U));
    } else {
        lv_label_set_text(s_lbl_speed, "--.-");
    }
    lv_label_set_text_fmt(s_lbl_max, "MAX %u km/h", (unsigned)t.max_speed_kmh);

    /* bars: throttle demand and PWM duty */
    lv_bar_set_value(s_bar_thr, t.demand_permille, LV_ANIM_OFF);
    lv_label_set_text_fmt(s_lbl_thr, "%u%%", (unsigned)((t.demand_permille + 5U) / 10U));
    lv_bar_set_value(s_bar_out, t.duty_permille, LV_ANIM_OFF);
    lv_label_set_text_fmt(s_lbl_out, "%u%%", (unsigned)((t.duty_permille + 5U) / 10U));

    /* grid */
    if (t.src != t.src_requested) {
        lv_label_set_text_fmt(s_val[V_SOURCE], "%s>%s", app_src_name((thr_src_t)t.src),
                              app_src_name((thr_src_t)t.src_requested));
    } else {
        lv_label_set_text(s_val[V_SOURCE], app_src_name((thr_src_t)t.src));
    }
    lv_label_set_text_fmt(s_val[V_DUTY], "%u.%u %%", (unsigned)(t.duty_permille / 10U),
                          (unsigned)(t.duty_permille % 10U));
    lv_label_set_text_fmt(s_val[V_RPM], "%u rpm", (unsigned)t.motor_rpm);
    if (!t.hall_enabled) {
        lv_label_set_text(s_val[V_HALL], "n/a");
    } else if (!t.hall_seen) {
        lv_label_set_text(s_val[V_HALL], "--");
    } else {
        const bool bad = (t.hall_state == 0U || t.hall_state == 7U);
        lv_label_set_text_fmt(s_val[V_HALL], "%u%u%u %s", (t.hall_state >> 2) & 1U,
                              (t.hall_state >> 1) & 1U, t.hall_state & 1U, bad ? "ERR" : "ok");
    }
    if (t.batt_valid) {
        lv_label_set_text_fmt(s_val[V_BATT], "%lu.%lu V", (unsigned long)(t.batt_mv / 1000U),
                              (unsigned long)((t.batt_mv % 1000U) / 100U));
    } else {
        lv_label_set_text(s_val[V_BATT], "--");
    }
    if (t.curr_valid) {
        const int32_t a10 = t.curr_ma / 100; /* 0.1 A */
        const int32_t mag = (a10 < 0) ? -a10 : a10;
        lv_label_set_text_fmt(s_val[V_CURR], "%s%ld.%ld A", (a10 < 0) ? "-" : "",
                              (long)(mag / 10), (long)(mag % 10));
    } else {
        lv_label_set_text(s_val[V_CURR], "n/a");
    }
    lv_label_set_text(s_val[V_BRAKE], t.brake ? "ON" : "off");
    lv_obj_set_style_text_color(s_val[V_BRAKE], t.brake ? GUI_COL_WARN : GUI_COL_TEXT, 0);
    lv_label_set_text(s_val[V_LIMIT], t.limiting ? "ACTIVE" : "off");
    lv_obj_set_style_text_color(s_val[V_LIMIT], t.limiting ? GUI_COL_WARN : GUI_COL_TEXT, 0);

    /* fault / hint line */
    const uint32_t shown = t.faults & ~FLT_WDT_RESET;
    if (shown != 0U) {
        char f[64];
        app_fault_string(shown, t.module_fault, f, sizeof(f));
        (void)snprintf(buf, sizeof(buf), LV_SYMBOL_WARNING " %s", f);
        lv_obj_set_style_text_color(s_lbl_fault, ((shown & FLT_CUT_MASK) != 0U) ? GUI_COL_ERR : GUI_COL_WARN, 0);
    } else if (t.state == CTRL_ST_WAIT_ZERO) {
        (void)snprintf(buf, sizeof(buf), "Release throttle to arm");
        lv_obj_set_style_text_color(s_lbl_fault, GUI_COL_WARN, 0);
    } else {
        (void)snprintf(buf, sizeof(buf), "No faults");
        lv_obj_set_style_text_color(s_lbl_fault, GUI_COL_MUTED, 0);
    }
    if (strcmp(lv_label_get_text(s_lbl_fault), buf) != 0) {
        lv_label_set_text(s_lbl_fault, buf); /* avoid restarting the scroll */
    }

    /* keep the switch in sync with the requested source (LCD/web/RS232) */
    if (!lv_obj_has_state(s_sw_ext, LV_STATE_PRESSED)) {
        const bool ext = (t.src_requested == THR_SRC_EXT);
        if (lv_obj_has_state(s_sw_ext, LV_STATE_CHECKED) != ext) {
            lv_obj_set_checked(s_sw_ext, ext);
        }
    }
}

static void refresh_timer_cb(lv_timer_t *timer)
{
    (void)timer;
    if (lv_screen_active() == s_scr_max) {
        update_max_screen();
    } else {
        update_dashboard();
    }
}

void gui_screens_create(void)
{
    build_dashboard();
    build_max_screen();
    update_dashboard();
    lv_screen_load(s_scr_dash);
    (void)lv_timer_create(refresh_timer_cb, CFG_GUI_REFRESH_MS, NULL);
}
