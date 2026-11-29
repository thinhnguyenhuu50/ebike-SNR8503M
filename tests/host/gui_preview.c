/**
 * @file    gui_preview.c
 * @brief   Host-side preview of the LCD screens (App/GUI/gui_screens.c) with
 *          stubbed telemetry and scripted touches. Writes build/<screen>.ppm.
 *          Run: make -C tests/host preview
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "lvgl.h"
#include "gui_priv.h"
#include "telemetry.h"
#include "esp_link.h"
#include "settings.h"
#include "control.h"

static uint16_t fb[240 * 320];
static uint32_t tick;
static int scenario;
static uint8_t g_max = 25;
static thr_src_t g_src = THR_SRC_EXT;
static int touch_x = -1, touch_y = -1;

void telemetry_get(telemetry_t *t) {
    memset(t, 0, sizeof(*t));
    t->uptime_ms = 123456; t->src = g_src; t->src_requested = g_src; t->armed = 1; t->max_speed_kmh = g_max;
    t->speed_valid = 1; t->speed_dkmh = 235; t->motor_rpm = 246; t->batt_valid = 1; t->batt_mv = 38420;
    t->hall_enabled = 1; t->hall_seen = 1; t->hall_state = 5; t->demand_permille = 640; t->duty_permille = 512;
    t->state = CTRL_ST_DRIVE;
    if (scenario == 1) { t->state = CTRL_ST_FAULT; t->faults = FLT_MODULE | FLT_BATT_UV; t->module_fault = 4;
        t->duty_permille = 0; t->speed_valid = 0; t->armed = 0; t->brake = 1; t->limiting = 1; t->curr_valid = 1; t->curr_ma = -1250; }
}
void esp_link_get_status(esp_status_t *s) { memset(s, 0, sizeof(*s)); s->link_ok = (scenario == 0); s->clients = 2; s->ready = 1; }
uint8_t settings_get_max_speed(void) { return g_max; }
bool settings_set_max_speed(uint8_t k, cmd_origin_t o) { (void)o; if (k < 10 || k > 35) return false; g_max = k; return true; }
bool settings_storage_ok(void) { return true; }
bool settings_save_pending(void) { return scenario == 2; }
bool control_request_source(thr_src_t s, cmd_origin_t o, const char **w) { (void)o; (void)w; g_src = s; return true; }

static uint32_t tick_cb(void) { return tick; }
static void flush_cb(lv_display_t *d, const lv_area_t *a, uint8_t *px) {
    const uint16_t *p = (const uint16_t *)px;
    for (int y = a->y1; y <= a->y2; y++) for (int x = a->x1; x <= a->x2; x++) fb[y * 240 + x] = *p++;
    lv_display_flush_ready(d);
}
static void touch_cb(lv_indev_t *i, lv_indev_data_t *d) { (void)i;
    if (touch_x >= 0) { d->point.x = touch_x; d->point.y = touch_y; d->state = LV_INDEV_STATE_PRESSED; } else d->state = LV_INDEV_STATE_RELEASED; }
static void run_ms(uint32_t ms) { for (uint32_t i = 0; i < ms; i += 5) { tick += 5; lv_timer_handler(); } }
/* Writes the framebuffer as a binary PPM (opens in any image viewer). */
static void dump(const char *name) {
    char path[128];
    snprintf(path, sizeof(path), "build/%s.ppm", name);
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); return; }
    fprintf(f, "P6\n240 320\n255\n");
    for (int i = 0; i < 240 * 320; i++) {
        const uint16_t v = fb[i];
        const unsigned char rgb[3] = { (unsigned char)(((v >> 11) & 31) * 255 / 31),
                                       (unsigned char)(((v >> 5) & 63) * 255 / 63),
                                       (unsigned char)((v & 31) * 255 / 31) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    printf("wrote %s\n", path);
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    lv_init();
    lv_tick_set_cb(tick_cb);
    lv_display_t *disp = lv_display_create(240, 320);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
    static uint8_t buf1[240 * 80 * 2];
    lv_display_set_buffers(disp, buf1, NULL, sizeof(buf1), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, flush_cb);
    lv_display_set_theme(disp, lv_theme_default_init(disp, GUI_COL_ACCENT, GUI_COL_WARN, true, &lv_font_montserrat_14));
    lv_indev_t *in = lv_indev_create(); lv_indev_set_type(in, LV_INDEV_TYPE_POINTER); lv_indev_set_read_cb(in, touch_cb);

    gui_screens_create();
    run_ms(500); dump("dash_drive");
    scenario = 1; run_ms(500); dump("dash_fault");
    scenario = 2;
    touch_x = 187; touch_y = 296; run_ms(100); touch_x = -1; run_ms(400);        /* tap "Max >" */
    dump("max_screen");
    touch_x = 176; touch_y = 250; run_ms(100); touch_x = -1; run_ms(200);        /* tap "+" */
    touch_x = 176; touch_y = 250; run_ms(100); touch_x = -1; run_ms(200);        /* tap "+" again */
    printf("max after two taps on +: %u (expected 27)\n", g_max);
    touch_x = 64; touch_y = 250; run_ms(1300); touch_x = -1; run_ms(300);        /* hold "-" (repeat) */
    printf("max after holding -: %u (expected < 27)\n", g_max);
    run_ms(300); dump("max_after");
    touch_x = 40; touch_y = 24; run_ms(100); touch_x = -1; run_ms(400);          /* Back */
    touch_x = 30; touch_y = 296; run_ms(100); touch_x = -1; run_ms(300);         /* toggle ext switch */
    printf("source after switch tap: %d (expected 0 = POT)\n", g_src);
    return 0;
}
