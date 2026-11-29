/**
 * @file    gui.h
 * @brief   LVGL user interface on the 240x320 ILI9341 (FSMC) + XPT2046 touch.
 *
 * Screens:
 *   - Dashboard: speed, throttle/PWM bars, source, RPM, Hall, battery,
 *                current, brake, limiter, faults, external-throttle switch,
 *                "Max speed" button.
 *   - Max speed: slider (fast) + "-" / "+" buttons (1 km/h steps).
 */
#ifndef GUI_H
#define GUI_H

#include "lvgl.h"

/** Period at which LVGL reads the touch panel. */
#define GUI_INDEV_READ_PERIOD_MS   10U

/** Initialises LCD, touch and LVGL and builds the screens. LVGL task only. */
void gui_init(void);

/** FreeRTOS task running LVGL (CubeMX task "GUI_Task", As external). */
void StartTask_LVGL(void *argument);

#endif /* GUI_H */
