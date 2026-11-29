/**
 * @file    gui.c
 * @brief   LVGL glue: LCD flush via memory-to-memory DMA, touch input, task.
 */
#include "gui.h"

#include "cmsis_os.h"
#include "dma.h"
#include "lcd.h"
#include "touch.h"
#include "config.h"
#include "board.h"
#include "gui_priv.h"
#include "log.h"
#include "supervisor.h"

/* Partial render buffers: a quarter of the screen each (RGB565, 2 bytes per
 * pixel), double buffered so LVGL renders into one while DMA pushes the other
 * to the LCD. lv_malloc() -> malloc -> __wrap_malloc -> pvPortMalloc, i.e.
 * they come from the FreeRTOS heap in external SRAM (main.c). */
#define GUI_DRAW_BUF_SIZE  (LCD_W * (LCD_H / 4) * 2)

/* A whole buffer is flushed with one DMA transfer of half-words (max 65535). */
_Static_assert((GUI_DRAW_BUF_SIZE / 2) <= 0xFFFFU, "draw buffer too large for a single DMA transfer");

/* Max time the LVGL task sleeps between lv_timer_handler() calls. */
#define GUI_MAX_SLEEP_MS   GUI_INDEV_READ_PERIOD_MS
/* The first full-screen render at -O0 can take a while. */
#define GUI_WDG_TIMEOUT_MS 3000U

static lv_display_t *current_disp;

/* -------------------------------------------------------------------------- */
/* Display                                                                    */
/* -------------------------------------------------------------------------- */

/* Called from the DMA2_Stream1 IRQ when the pixel transfer is done. */
static void lcd_dma_xfer_done(DMA_HandleTypeDef *hdma)
{
    (void)hdma;
    if (current_disp != NULL) {
        lv_display_flush_ready(current_disp);
    }
}

static void lcd_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    uint32_t pixels = lv_area_get_size(area);

    lcd_set_address(area->x1, area->y1, area->x2, area->y2);

    /* Memory-to-memory DMA: source (px_map) increments, destination (LCD RAM
     * register on the FSMC) stays fixed. See MX_DMA_Init(). */
    if (HAL_DMA_Start_IT(&hdma_memtomem_dma2_stream1, (uint32_t)px_map,
                         (uint32_t)&LCD->LCD_RAM, pixels) != HAL_OK) {
        /* DMA busy or in error: fall back to a CPU copy so LVGL doesn't hang. */
        const uint16_t *p = (const uint16_t *)px_map;
        while (pixels--) {
            LCD->LCD_RAM = *p++;
        }
        lv_display_flush_ready(disp);
    }
}

/* -------------------------------------------------------------------------- */
/* Touch                                                                      */
/* -------------------------------------------------------------------------- */
static void touch_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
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
/* Init + task                                                                */
/* -------------------------------------------------------------------------- */
void gui_init(void)
{
    lcd_init();

    /* touch_Init() reads the calibration from the shared I2C EEPROM. */
    board_i2c_lock();
    touch_Init();
    board_i2c_unlock();

    lv_init();
    lv_tick_set_cb(HAL_GetTick);

    /* Display + DMA flush */
    HAL_DMA_RegisterCallback(&hdma_memtomem_dma2_stream1, HAL_DMA_XFER_CPLT_CB_ID, lcd_dma_xfer_done);
    HAL_DMA_RegisterCallback(&hdma_memtomem_dma2_stream1, HAL_DMA_XFER_ERROR_CB_ID, lcd_dma_xfer_done);

    current_disp = lv_display_create(LCD_W, LCD_H);
    lv_display_set_color_format(current_disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_flush_cb(current_disp, lcd_flush_cb);

    void *draw_buf1 = lv_malloc(GUI_DRAW_BUF_SIZE);
    void *draw_buf2 = lv_malloc(GUI_DRAW_BUF_SIZE);
    if (draw_buf1 == NULL || draw_buf2 == NULL) {
        Error_Handler(); /* external SRAM heap exhausted / not set up */
    }
    lv_display_set_buffers(current_disp, draw_buf1, draw_buf2, GUI_DRAW_BUF_SIZE,
                           LV_DISPLAY_RENDER_MODE_PARTIAL);

    lv_theme_t *th = lv_theme_default_init(current_disp, GUI_COL_ACCENT, GUI_COL_WARN, true,
                                           &lv_font_montserrat_14);
    lv_display_set_theme(current_disp, th);

    /* Touch input */
    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, touch_read_cb);
    lv_timer_set_period(lv_indev_get_read_timer(indev), GUI_INDEV_READ_PERIOD_MS);

    gui_screens_create();
}

void StartTask_LVGL(void *argument)
{
    (void)argument;

    gui_init();
    LOG_I("GUI", "LVGL ready");
    supervisor_register(HB_GUI, GUI_WDG_TIMEOUT_MS);

    for (;;) {
        /* lv_timer_handler() takes the LVGL lock itself (LV_USE_OS). Other
         * tasks must wrap LVGL calls in lv_lock()/lv_unlock(); this GUI only
         * touches LVGL from timers running inside this task. */
        uint32_t sleep_ms = lv_timer_handler();
        supervisor_kick(HB_GUI);
        if (sleep_ms > GUI_MAX_SLEEP_MS) {
            sleep_ms = GUI_MAX_SLEEP_MS;
        } else if (sleep_ms == 0U) {
            sleep_ms = 1U;
        }
        osDelay(sleep_ms);
    }
}
