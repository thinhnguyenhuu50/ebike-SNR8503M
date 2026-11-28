#ifndef GUI_H
#define GUI_H

#include "lvgl.h"

/* Period at which LVGL reads the touch panel. While the button is held, the
 * button callback receives LV_EVENT_PRESSING once per read, so this is also the
 * period at which the press counter counts up. */
#define GUI_INDEV_READ_PERIOD_MS   10U

/* A press counts as a "short press" once it has been held this long. */
#define GUI_SHORT_PRESS_MS         50U

/* Initialise LVGL, the LCD + DMA flush, the touch input and the demo screen.
 * Must be called from the LVGL task (StartTask_LVGL does this). */
void gui_init(void);

/* FreeRTOS task running LVGL (created in freertos.c as GUI_Task). */
void StartTask_LVGL(void *argument);

#endif // GUI_H
