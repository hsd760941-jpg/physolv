#include "render.h"
#include "arabic.h"
#include "config.h"
#include "font_ar.h"
#include <gint/display.h>
#include <string.h>

int r_draw_glyph(int x, int y, uint16_t cp, uint16_t color, int clip_top, int clip_bot)
{
    const ar_glyph_t *g = font_ar_get(cp);
    int w = g->width;
    if (w <= 0) return 0;

    if (clip_top < 0) clip_top = 0;
    if (clip_bot > DHEIGHT) clip_bot = DHEIGHT;

    if (y + FONT_CELL_H <= clip_top || y >= clip_bot) return w;
    if (x + w <= 0 || x >= DWIDTH) return w;

    int row_start = (y < clip_top) ? (clip_top - y) : 0;
    int row_end   = (y + FONT_CELL_H > clip_bot) ? (clip_bot - y) : FONT_CELL_H;
    int col_start = (x < 0) ? -x : 0;
    int col_end   = (x + w > DWIDTH) ? (DWIDTH - x) : w;

    uint16_t *vram = gint_vram;
    for (int ry = row_start; ry < row_end; ry++) {
        uint16_t bits = g->rows[ry];
        if (!bits) continue;
        uint16_t *dst = &vram[(y + ry) * DWIDTH + x];
        for (int rx = col_start; rx < col_end; rx++) {
            if (bits & (1U << (FONT_CELL_W - 1 - rx))) {
                dst[rx] = color;
            }
        }
    }

    return w;
}

static uint16_t g_render_glyphs[MAX_LINE_GLYPHS];

void r_draw_text_box(int x_left, int x_right, int y, const char *utf8, size_t len,
                     uint16_t color, int clip_top, int clip_bot, int dir_mode)
{
    if (!utf8 || len == 0) return;

    int n = ar_shape_line(utf8, len, g_render_glyphs, MAX_LINE_GLYPHS);
    if (n <= 0) return;

    int is_rtl = ar_reorder_visual(g_render_glyphs, n, dir_mode);

    int total_w = 0;
    for (int i = 0; i < n; i++) {
        total_w += font_ar_get(g_render_glyphs[i])->width;
    }

    int x = is_rtl ? (x_right - total_w) : x_left;
    for (int i = 0; i < n; i++) {
        const ar_glyph_t *g = font_ar_get(g_render_glyphs[i]);
        if (x >= x_left - FONT_CELL_W && x < x_right) {
            r_draw_glyph(x, y, g_render_glyphs[i], color, clip_top, clip_bot);
        }
        x += g->width;
        if (x >= x_right) break;
    }
}

int r_draw_ascii(int x, int y, const char *s, uint16_t color)
{
    if (!s) return x;
    while (*s) {
        uint8_t ch = (uint8_t)*s++;
        if (ch < 0x20 || ch > 0x7E) ch = '?';
        x += r_draw_glyph(x, y, ch, color, 0, DHEIGHT);
    }
    return x;
}

int r_measure_ascii(const char *s)
{
    if (!s) return 0;
    int w = 0;
    while (*s) {
        uint8_t ch = (uint8_t)*s++;
        if (ch < 0x20 || ch > 0x7E) ch = '?';
        w += font_ar_get(ch)->width;
    }
    return w;
}

void r_draw_box(int x0, int y0, int x1, int y1, uint16_t fill, uint16_t border)
{
    drect(x0, y0, x1, y1, fill);
    drect(x0, y0, x1, y0, border);
    drect(x0, y1, x1, y1, border);
    drect(x0, y0, x0, y1, border);
    drect(x1, y0, x1, y1, border);
}

void r_clear(void)
{
    dclear(COL_BG);
}

void r_draw_header(const char *ar_title_utf8, const char *left_ascii)
{
    drect(0, 0, SCREEN_W - 1, TOP_BAR_H - 1, COL_HDR_BLUE);
    drect(0, TOP_BAR_H - 1, SCREEN_W - 1, TOP_BAR_H - 1, COL_HDR_BORDER);

    int left_w = 0;
    if (left_ascii && left_ascii[0]) {
        left_w = r_draw_ascii(8, 3, left_ascii, COL_CYAN) + 6;
    } else {
        left_w = 8;
    }

    if (ar_title_utf8 && ar_title_utf8[0]) {
        r_draw_text_box(left_w, SCREEN_W - 8, 2,
                        ar_title_utf8, strlen(ar_title_utf8),
                        COL_TEXT, 0, TOP_BAR_H - 1, app_is_arabic() ? 2 : 1);
    }
}

void r_draw_fkeybar(const char *f1, const char *f2, const char *f3,
                    const char *f4, const char *f5, const char *f6)
{
    const char *labels[6] = { f1, f2, f3, f4, f5, f6 };
    int y0 = SCREEN_H - BOT_BAR_H;
    int cell_w = SCREEN_W / 6;

    drect(0, y0, SCREEN_W - 1, SCREEN_H - 1, COL_BG_BAR);
    drect(0, y0, SCREEN_W - 1, y0, COL_BORDER);

    for (int i = 0; i < 6; i++) {
        int x0 = i * cell_w;
        int x1 = (i == 5) ? (SCREEN_W - 1) : (x0 + cell_w - 1);
        if (i > 0) {
            drect(x0, y0 + 2, x0, SCREEN_H - 2, COL_BORDER);
        }
        if (labels[i] && labels[i][0]) {
            uint16_t col = (i == 5) ? COL_RES_TEXT : COL_TEXT;
            int lw = r_measure_ascii(labels[i]);
            int tx = x0 + (x1 - x0 + 1 - lw) / 2;
            r_draw_ascii(tx, y0 + 1, labels[i], col);
        }
    }
}

void r_draw_scrollbar(int top_idx, int max_top, int y_top, int height)
{
    if (max_top <= 0 || height <= 8) return;

    int sx = SCREEN_W - 5;
    drect(sx, y_top, sx + 2, y_top + height - 1, COL_SCROLL_TRK);

    int total = max_top + MENU_ROWS_VIS;
    int thumb_h = (height * MENU_ROWS_VIS) / total;
    if (thumb_h < 14) thumb_h = 14;
    if (thumb_h > height) thumb_h = height;

    int travel = height - thumb_h;
    int thumb_y = y_top + (top_idx * travel) / max_top;
    drect(sx, thumb_y, sx + 2, thumb_y + thumb_h - 1, COL_SCROLL_THB);
}
