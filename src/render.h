#ifndef PHYSOLV_RENDER_H
#define PHYSOLV_RENDER_H

#include <stddef.h>
#include <stdint.h>

/* Draw a single 12x16 glyph directly to gint_vram with vertical clipping. */
int r_draw_glyph(int x, int y, uint16_t cp, uint16_t color, int clip_top, int clip_bot);

/* Draw a shaped & BiDi-reordered UTF-8 string inside [x_left, x_right].
   dir_mode: 0 = auto, 1 = force LTR, 2 = force RTL. */
void r_draw_text_box(int x_left, int x_right, int y, const char *utf8, size_t len,
                     uint16_t color, int clip_top, int clip_bot, int dir_mode);

/* Draw plain ASCII string (fast UI chrome). Returns ending x. */
int r_draw_ascii(int x, int y, const char *s, uint16_t color);

/* Measure pixel width of plain ASCII string. */
int r_measure_ascii(const char *s);

/* Draw filled rectangle with 1px outline. */
void r_draw_box(int x0, int y0, int x1, int y1, uint16_t fill, uint16_t border);

/* Clear full screen to COL_BG. */
void r_clear(void);

/* Draw blue top header bar: right-aligned Arabic title, left-aligned ASCII tag. */
void r_draw_header(const char *ar_title_utf8, const char *left_ascii);

/* Draw bottom F1..F6 function key bar. */
void r_draw_fkeybar(const char *f1, const char *f2, const char *f3,
                    const char *f4, const char *f5, const char *f6);

/* Draw vertical scrollbar along the right edge of a list area. */
void r_draw_scrollbar(int top_idx, int max_top, int y_top, int height);

#endif /* PHYSOLV_RENDER_H */
