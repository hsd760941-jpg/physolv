#ifndef PHYSOLV_CONFIG_H
#define PHYSOLV_CONFIG_H

#include "calc_launcher.h"
#include <gint/display.h>
#include <stdint.h>

/* Warm low-contrast reading theme RGB565 palette */
#define WARM_BG          ((uint16_t)0x18A2) /* #1A1612 */
#define WARM_TEXT        ((uint16_t)0x4A27) /* #4D4339 */
#define WARM_BORDER      ((uint16_t)0x2103) /* #26201B */

/* fx-CG50 native VRAM resolution (matches gint DWIDTH x DHEIGHT) */
#define SCREEN_W        396
#define SCREEN_H        224

/* Shared layout geometry */
#define TOP_BAR_H        22
#define BOT_BAR_H        18
#define MENU_TOP         24
#define MENU_BOTTOM     204
#define MENU_H          (MENU_BOTTOM - MENU_TOP)
#define MENU_ROW_H       18
#define MENU_ROWS_VIS   (MENU_H / MENU_ROW_H) /* 10 rows */

/* Solver screen layout */
#define EQ_TOP           25
#define EQ_BOTTOM        46
#define VAR_START_Y      50
#define VAR_ROW_H        24
#define RES_TOP         151
#define RES_BOTTOM      201

/* Limits */
#define MAX_VARS          6
#define MAX_INPUT_LEN    18
#define MAX_LINE_GLYPHS 256

/* Dark-mode RGB565 palette (C_RGB takes 5-bit 0..31 channels) */
#define COL_BG           (app_is_warm_theme() ? WARM_BG     : C_RGB(2, 3, 5))
#define COL_BG_BAR       (app_is_warm_theme() ? WARM_BG     : C_RGB(4, 6, 10))
#define COL_HDR_BLUE     (app_is_warm_theme() ? WARM_BG     : C_RGB(3, 10, 22))
#define COL_HDR_BORDER   (app_is_warm_theme() ? WARM_BORDER : C_RGB(7, 17, 30))
#define COL_SEL_GREEN    (app_is_warm_theme() ? WARM_BORDER : C_RGB(3, 13, 6))
#define COL_SEL_BORDER   (app_is_warm_theme() ? WARM_TEXT   : C_RGB(6, 27, 12))
#define COL_EQ_BG        (app_is_warm_theme() ? WARM_BG     : C_RGB(3, 6, 13))
#define COL_EQ_BORDER    (app_is_warm_theme() ? WARM_BORDER : C_RGB(6, 20, 28))
#define COL_EQ_TEXT      (app_is_warm_theme() ? WARM_TEXT   : C_RGB(10, 28, 31))
#define COL_RES_BG       (app_is_warm_theme() ? WARM_BG     : C_RGB(2, 11, 5))
#define COL_RES_BORDER   (app_is_warm_theme() ? WARM_BORDER : C_RGB(6, 28, 12))
#define COL_RES_TEXT     (app_is_warm_theme() ? WARM_TEXT   : C_RGB(15, 31, 18))
#define COL_ERR_BG       (app_is_warm_theme() ? WARM_BG     : C_RGB(12, 3, 3))
#define COL_ERR_BORDER   (app_is_warm_theme() ? WARM_BORDER : C_RGB(30, 10, 10))
#define COL_ERR_TEXT     (app_is_warm_theme() ? WARM_TEXT   : C_RGB(31, 16, 16))
#define COL_INPUT_BG     (app_is_warm_theme() ? WARM_BG     : C_RGB(3, 5, 9))
#define COL_INPUT_ACT    (app_is_warm_theme() ? WARM_BORDER : C_RGB(5, 10, 18))
#define COL_INPUT_BORDER (app_is_warm_theme() ? WARM_BORDER : C_RGB(9, 13, 19))
#define COL_INPUT_FOCUS  (app_is_warm_theme() ? WARM_TEXT   : C_RGB(10, 24, 31))
#define COL_BORDER       (app_is_warm_theme() ? WARM_BORDER : C_RGB(9, 12, 17))
#define COL_TEXT         (app_is_warm_theme() ? WARM_TEXT   : C_RGB(30, 30, 31))
#define COL_TEXT_DIM     (app_is_warm_theme() ? WARM_TEXT   : C_RGB(17, 19, 23))
#define COL_GOLD         (app_is_warm_theme() ? WARM_TEXT   : C_RGB(31, 25, 8))
#define COL_CYAN         (app_is_warm_theme() ? WARM_TEXT   : C_RGB(10, 27, 31))
#define COL_SCROLL_TRK   (app_is_warm_theme() ? WARM_BORDER : C_RGB(6, 8, 12))
#define COL_SCROLL_THB   (app_is_warm_theme() ? WARM_TEXT   : C_RGB(12, 22, 16))
#define COL_ROW_ACT      (app_is_warm_theme() ? WARM_BORDER : C_RGB(4, 7, 13))

#endif /* PHYSOLV_CONFIG_H */
