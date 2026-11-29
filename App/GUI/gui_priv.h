/**
 * @file    gui_priv.h
 * @brief   Internal interface between the GUI glue and the screens.
 */
#ifndef GUI_PRIV_H
#define GUI_PRIV_H

#include "lvgl.h"

/* Palette (dark theme, high contrast for outdoor use). */
#define GUI_COL_BG        lv_color_hex(0x0E1216)
#define GUI_COL_PANEL     lv_color_hex(0x1B2229)
#define GUI_COL_TEXT      lv_color_hex(0xF2F5F7)
#define GUI_COL_MUTED     lv_color_hex(0x8A97A3)
#define GUI_COL_ACCENT    lv_color_hex(0x2F9BFF)
#define GUI_COL_OK        lv_color_hex(0x2FBF71)
#define GUI_COL_WARN      lv_color_hex(0xF2A93B)
#define GUI_COL_ERR       lv_color_hex(0xE5484D)

/** Builds both screens and loads the dashboard. */
void gui_screens_create(void);

#endif /* GUI_PRIV_H */
