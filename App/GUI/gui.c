#include "gui.h"
#include "cmsis_os.h"
#include "dma.h"
#include "lcd.h"
#include "touch.h"

/* Partial render buffers: a quarter of the screen each (RGB565, 2 bytes/pixel),
 * double-buffered so LVGL can render into one while DMA pushes the other to the
 * LCD. They are allocated with lv_malloc(), which goes malloc -> __wrap_malloc ->
 * pvPortMalloc, so they come from the FreeRTOS heap in external SRAM
 * (ucExternalHeap, main.c) together with all other LVGL objects. */
#define GUI_DRAW_BUF_SIZE  (LCD_W * (LCD_H / 4) * 2)   /* bytes per buffer */

/* A whole buffer is flushed with one DMA transfer of half-words (max 65535). */
_Static_assert((GUI_DRAW_BUF_SIZE / 2) <= 0xFFFFU, "draw buffer too large for a single DMA transfer");

/* Max time the LVGL task sleeps between lv_timer_handler() calls. */
#define GUI_MAX_SLEEP_MS  GUI_INDEV_READ_PERIOD_MS

/* Number of PRESSING events (counter ticks) that make up a short press. */
#define GUI_SHORT_PRESS_TICKS  (GUI_SHORT_PRESS_MS / GUI_INDEV_READ_PERIOD_MS)

static lv_display_t * current_disp;

static lv_obj_t * status_label;

/* Press counter: counts up once every GUI_INDEV_READ_PERIOD_MS while the
 * button is held, and goes back to 0 when it is released. */
static uint32_t press_counter;
static uint32_t short_press_count;

/* -------------------------------------------------------------------------- */
/* Display                                                                    */
/* -------------------------------------------------------------------------- */

/* Called from the DMA2_Stream0 IRQ when the pixel transfer is done. */
static void lcd_dma_xfer_done(DMA_HandleTypeDef *hdma)
{
    (void)hdma;
    if (current_disp != NULL) {
        lv_display_flush_ready(current_disp);
    }
}

static void lcd_flush_cb(lv_display_t * disp, const lv_area_t * area, uint8_t * px_map)
{
    uint32_t pixels = lv_area_get_size(area);

    lcd_set_address(area->x1, area->y1, area->x2, area->y2);

    /* Memory-to-memory DMA: source (px_map) increments, destination (LCD RAM
     * register on the FSMC) stays fixed. See MX_DMA_Init(). */
    if (HAL_DMA_Start_IT(&hdma_memtomem_dma2_stream0, (uint32_t)px_map,
                         (uint32_t)&LCD->LCD_RAM, pixels) != HAL_OK) {
        /* DMA busy or in error: fall back to a CPU copy so LVGL doesn't hang. */
        const uint16_t * p = (const uint16_t *)px_map;
        while (pixels--) {
            LCD->LCD_RAM = *p++;
        }
        lv_display_flush_ready(disp);
    }
}

/* -------------------------------------------------------------------------- */
/* Touch                                                                      */
/* -------------------------------------------------------------------------- */

static void touch_read_cb(lv_indev_t * indev, lv_indev_data_t * data)
{
    (void)indev;

    if (touch_IsTouched()) {
        touch_Scan();
        uint16_t x = touch_GetX();
        uint16_t y = touch_GetY();
        data->point.x = (x < LCD_W) ? x : (LCD_W - 1);
        data->point.y = (y < LCD_H) ? y : (LCD_H - 1);
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

/* -------------------------------------------------------------------------- */
/* Button                                                                     */
/* -------------------------------------------------------------------------- */

static void on_short_press(void)
{
    short_press_count++;
    lv_label_set_text_fmt(status_label, "Short presses: %" LV_PRIu32, short_press_count);
}

static void button_event_cb(lv_event_t * e)
{
    switch (lv_event_get_code(e)) {
    case LV_EVENT_PRESSED:
        /* Button just went down: start counting from 0. */
        press_counter = 0;
        break;

    case LV_EVENT_PRESSING:
        /* Sent once per touch read (every GUI_INDEV_READ_PERIOD_MS) while held.
         * Held time = press_counter * GUI_INDEV_READ_PERIOD_MS. */
        press_counter++;
        if (press_counter == GUI_SHORT_PRESS_TICKS) {
            /* Held for GUI_SHORT_PRESS_MS: trigger the short press once. */
            on_short_press();
        }
        break;

    case LV_EVENT_RELEASED:
    case LV_EVENT_PRESS_LOST:
        /* Finger lifted or slid off the button: reset. */
        press_counter = 0;
        break;

    default:
        break;
    }
}

static void gui_create_screen(void)
{
    lv_obj_t * scr = lv_screen_active();

    lv_obj_t * btn = lv_button_create(scr);
    lv_obj_set_size(btn, 140, 60);
    lv_obj_center(btn);
    lv_obj_add_event_cb(btn, button_event_cb, LV_EVENT_ALL, NULL);

    lv_obj_t * btn_label = lv_label_create(btn);
    lv_label_set_text(btn_label, "Press me");
    lv_obj_center(btn_label);

    status_label = lv_label_create(scr);
    lv_label_set_text(status_label, "Short presses: 0");
    lv_obj_align_to(status_label, btn, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
}

/* -------------------------------------------------------------------------- */
/* Init + task                                                                */
/* -------------------------------------------------------------------------- */

void gui_init(void)
{
    lcd_init();
    touch_Init();

    lv_init();
    lv_tick_set_cb(HAL_GetTick);

    /* Display + DMA flush */
    HAL_DMA_RegisterCallback(&hdma_memtomem_dma2_stream0, HAL_DMA_XFER_CPLT_CB_ID, lcd_dma_xfer_done);
    HAL_DMA_RegisterCallback(&hdma_memtomem_dma2_stream0, HAL_DMA_XFER_ERROR_CB_ID, lcd_dma_xfer_done);

    current_disp = lv_display_create(LCD_W, LCD_H);
    lv_display_set_color_format(current_disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_flush_cb(current_disp, lcd_flush_cb);

    void * draw_buf1 = lv_malloc(GUI_DRAW_BUF_SIZE);
    void * draw_buf2 = lv_malloc(GUI_DRAW_BUF_SIZE);
    if (draw_buf1 == NULL || draw_buf2 == NULL) {
        Error_Handler();   /* external SRAM heap exhausted / not set up */
    }
    lv_display_set_buffers(current_disp, draw_buf1, draw_buf2, GUI_DRAW_BUF_SIZE,
                           LV_DISPLAY_RENDER_MODE_PARTIAL);

    /* Touch input */
    lv_indev_t * indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, touch_read_cb);
    lv_timer_set_period(lv_indev_get_read_timer(indev), GUI_INDEV_READ_PERIOD_MS);

    gui_create_screen();
}

void StartTask_LVGL(void *argument)
{
    (void)argument;

    gui_init();

    for (;;) {
        /* lv_timer_handler() takes the LVGL lock itself (LV_USE_OS). Other
         * tasks must wrap LVGL calls in lv_lock()/lv_unlock(). */
        uint32_t sleep_ms = lv_timer_handler();
        if (sleep_ms > GUI_MAX_SLEEP_MS) {
            sleep_ms = GUI_MAX_SLEEP_MS;
        } else if (sleep_ms == 0U) {
            sleep_ms = 1U;
        }
        osDelay(sleep_ms);
    }
}
