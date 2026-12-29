#include "calc_launcher.h"
#include <gint/display.h>
#include <gint/gint.h>
#include <gint/keyboard.h>
#include <gint/keycodes.h>
#include <gint/timer.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* =========================================================================
 * Casio fx-991ES PLUS Monochrome Dot-Matrix LCD Palette
 * ========================================================================= */
#define CL_COL_BG_NORM  ((uint16_t)0x8C90)  /* Muted gray-olive #8A9082 */
#define CL_COL_FG_NORM  ((uint16_t)0x1903)  /* Dark charcoal    #1E211B */
#define CL_COL_BG_WARM  ((uint16_t)0x18A2)  /* Warm dim bg      #1A1612 */
#define CL_COL_FG_WARM  ((uint16_t)0x4A27)  /* Warm dim fg      #4D4339 */

/* 384x216 active area centered inside 396x224 fx-CG50 native VRAM */
#define CL_LCD_X0       6
#define CL_LCD_Y0       4
#define CL_LCD_W        384
#define CL_LCD_H        216
#define CL_LCD_X1       (CL_LCD_X0 + CL_LCD_W - 1)
#define CL_LCD_Y1       (CL_LCD_Y0 + CL_LCD_H - 1)

#define CL_INPUT_LEN    42
#define CL_RES_LEN      28
#define CL_MAX_DEPTH    8
#define CL_MAX_VIS_BIG  11

/* Exclude GETKEY_POWEROFF and GETKEY_MENU so we intercept them cleanly. */
#define APP_GETKEY_OPTS (GETKEY_MOD_SHIFT | GETKEY_MOD_ALPHA | GETKEY_BACKLIGHT | GETKEY_REP_ARROWS)

/* =========================================================================
 * 5x7 Dot-Matrix Font Table (bits 4..0 per row)
 * ========================================================================= */
typedef struct {
    char ch;
    uint8_t rows[7];
} cl_dm_glyph_t;

static const cl_dm_glyph_t CL_DM_FONT[] = {
    { ' ', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
    { '0', { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E } },
    { '1', { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { '2', { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F } },
    { '3', { 0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E } },
    { '4', { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 } },
    { '5', { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E } },
    { '6', { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E } },
    { '7', { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 } },
    { '8', { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E } },
    { '9', { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C } },
    { '.', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C } },
    { '+', { 0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00 } },
    { '-', { 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00 } },
    { '*', { 0x00, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x00 } }, /* x */
    { '/', { 0x00, 0x04, 0x00, 0x1F, 0x00, 0x04, 0x00 } }, /* div */
    { '(', { 0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02 } },
    { ')', { 0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08 } },
    { 'E', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F } },
    { 'A', { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } },
    { 'n', { 0x00, 0x00, 0x16, 0x19, 0x11, 0x11, 0x11 } },
    { 's', { 0x00, 0x00, 0x0F, 0x10, 0x0E, 0x01, 0x1E } },
    { 'M', { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 } },
    { 'a', { 0x00, 0x00, 0x0E, 0x01, 0x0F, 0x11, 0x0F } },
    { 't', { 0x08, 0x08, 0x1C, 0x08, 0x08, 0x09, 0x06 } },
    { 'h', { 0x10, 0x10, 0x16, 0x19, 0x11, 0x11, 0x11 } },
    { 'S', { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E } },
    { 'y', { 0x00, 0x00, 0x11, 0x11, 0x0F, 0x01, 0x0E } },
    { 'x', { 0x00, 0x00, 0x11, 0x0A, 0x04, 0x0A, 0x11 } },
    { 'R', { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 } },
    { 'O', { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
    { 'r', { 0x00, 0x00, 0x16, 0x19, 0x10, 0x10, 0x10 } },
};

#define CL_DM_COUNT ((int)(sizeof(CL_DM_FONT) / sizeof(CL_DM_FONT[0])))

/* Crisp small 6x9 font strictly for top indicators: [D] and Math */
typedef struct {
    char ch;
    uint8_t rows[9];
} cl_ind_glyph_t;

static const cl_ind_glyph_t CL_IND_FONT[] = {
    { 'D', { 0x3C, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x3C } },
    { 'M', { 0x22, 0x36, 0x2A, 0x2A, 0x22, 0x22, 0x22, 0x22, 0x22 } },
    { 'a', { 0x00, 0x00, 0x1C, 0x02, 0x1E, 0x22, 0x22, 0x26, 0x1A } },
    { 't', { 0x08, 0x08, 0x3C, 0x08, 0x08, 0x08, 0x08, 0x0A, 0x04 } },
    { 'h', { 0x20, 0x20, 0x2C, 0x32, 0x22, 0x22, 0x22, 0x22, 0x22 } },
};

#define CL_IND_COUNT ((int)(sizeof(CL_IND_FONT) / sizeof(CL_IND_FONT[0])))

/* =========================================================================
 * Static BSS State (strict SH-4A < 512 B stack rule)
 * ========================================================================= */
static char   g_expr[CL_INPUT_LEN];
static int    g_expr_len = 0;
static char   g_res_disp[CL_RES_LEN];
static char   g_tmp_res[CL_RES_LEN];
static int    g_has_eval = 0;
static double g_ans = 0.0;
static int    g_cursor_on = 1;
static volatile int g_cl_timeout = 0;

/* Global app state flags */
static int g_app_unlocked = 0;
static int g_app_reset = 0;
static int g_app_lang_ar = 0;     /* 0 = EN (default), 1 = AR */
static int g_app_warm_theme = 0;  /* 0 = standard dark, 1 = warm low-contrast */
static int g_in_calc_overlay = 0;
static int g_acon_streak = 0;

/* Parser state in static BSS */
static const char *g_p = NULL;
static int         g_p_err = 0;

int app_is_arabic(void)       { return g_app_lang_ar; }
int app_is_warm_theme(void)   { return g_app_warm_theme; }
int app_is_unlocked(void)     { return g_app_unlocked; }
int app_reset_requested(void) { return g_app_reset; }
void app_clear_reset(void)    { g_app_reset = 0; g_acon_streak = 0; }

void app_wait_key_release(int key)
{
    clearevents();
    while (keydown(key)) {
        clearevents();
    }
}

static void cl_set_str(char *dst, size_t sz, const char *src)
{
    size_t i = 0;
    if (src) {
        while (src[i] != '\0' && i + 1 < sz) {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = '\0';
}

/* =========================================================================
 * Pure-C SH-4A-safe number formatter (NO snprintf, NO %f/%g/%llu, NO -lm)
 * ========================================================================= */
static int cl_is_finite(double x)
{
    union { double d; uint64_t u; } v;
    v.d = x;
    return ((v.u >> 52) & 0x7FFU) != 0x7FFU;
}

static double cl_pow10(int exp10)
{
    double p = 1.0;
    double base = 10.0;
    while (exp10 > 0) {
        if (exp10 & 1) p *= base;
        exp10 >>= 1;
        if (exp10 > 0) base *= base;
    }
    return p;
}

static size_t cl_append_u32(char *out, size_t out_sz, size_t pos, uint32_t v)
{
    char rev[12];
    size_t n = 0;
    if (v == 0) {
        rev[n++] = '0';
    } else {
        while (v > 0 && n < sizeof(rev)) {
            rev[n++] = (char)('0' + (v % 10U));
            v /= 10U;
        }
    }
    while (n > 0 && pos + 1 < out_sz) out[pos++] = rev[--n];
    return pos;
}

static size_t cl_append_frac(char *out, size_t out_sz, size_t pos,
                             uint32_t fpart, int decimals)
{
    if (decimals <= 0 || fpart == 0) return pos;
    char fbuf[8];
    if (decimals > 6) decimals = 6;
    uint32_t tmp = fpart;
    for (int i = decimals - 1; i >= 0; i--) {
        fbuf[i] = (char)('0' + (tmp % 10U));
        tmp /= 10U;
    }
    int len = decimals;
    while (len > 0 && fbuf[len - 1] == '0') len--;
    if (len == 0) return pos;
    if (pos + 1 < out_sz) out[pos++] = '.';
    for (int i = 0; i < len && pos + 1 < out_sz; i++) out[pos++] = fbuf[i];
    return pos;
}

static void cl_format_double(double val, char *out, size_t out_sz)
{
    if (!out || out_sz < 8) return;
    if (!cl_is_finite(val)) {
        cl_set_str(out, out_sz, "Math ERROR");
        return;
    }
    double av = (val < 0.0) ? -val : val;
    if (val == 0.0 || av < 1e-300) {
        cl_set_str(out, out_sz, "0");
        return;
    }
    int neg = (val < 0.0);
    val = av;
    size_t pos = 0;

    if (val >= 1e8 || val < 1e-3) {
        int exp10 = 0;
        while (val >= 1e16 && exp10 < 310) { val /= 1e16; exp10 += 16; }
        while (val >= 1e8  && exp10 < 310) { val /= 1e8;  exp10 += 8;  }
        while (val >= 1e4  && exp10 < 310) { val /= 1e4;  exp10 += 4;  }
        while (val >= 1e2  && exp10 < 310) { val /= 1e2;  exp10 += 2;  }
        while (val >= 10.0 && exp10 < 310) { val /= 10.0; exp10 += 1;  }

        while (val < 1e-16 && exp10 > -310) { val *= 1e16; exp10 -= 16; }
        while (val < 1e-8  && exp10 > -310) { val *= 1e8;  exp10 -= 8;  }
        while (val < 1e-4  && exp10 > -310) { val *= 1e4;  exp10 -= 4;  }
        while (val < 1e-2  && exp10 > -310) { val *= 1e2;  exp10 -= 2;  }
        while (val < 1.0   && exp10 > -310) { val *= 10.0; exp10 -= 1;  }

        uint32_t scaled = (uint32_t)(val * 100000.0 + 0.5);
        if (scaled >= 1000000U) { scaled = 100000U; exp10++; }
        if (neg && pos + 1 < out_sz) out[pos++] = '-';
        pos = cl_append_u32(out, out_sz, pos, scaled / 100000U);
        pos = cl_append_frac(out, out_sz, pos, scaled % 100000U, 5);
        if (pos + 1 < out_sz) out[pos++] = 'E';
        if (exp10 < 0) {
            if (pos + 1 < out_sz) out[pos++] = '-';
            pos = cl_append_u32(out, out_sz, pos, (uint32_t)(-exp10));
        } else {
            pos = cl_append_u32(out, out_sz, pos, (uint32_t)exp10);
        }
        out[pos] = '\0';
        return;
    }

    uint32_t ipart = (uint32_t)val;
    double rem = val - (double)ipart;
    if (rem < 0.0) rem = 0.0;

    int decimals = 6;
    uint32_t scale = 1000000U;
    if (ipart >= 1000000U)     { decimals = 0; scale = 1U;       }
    else if (ipart >= 10000U)  { decimals = 2; scale = 100U;     }
    else if (ipart >= 100U)    { decimals = 3; scale = 1000U;    }
    else if (ipart >= 10U)     { decimals = 5; scale = 100000U;  }
    else                       { decimals = 6; scale = 1000000U; }

    uint32_t fpart = (uint32_t)(rem * (double)scale + 0.5);
    if (fpart >= scale) {
        fpart = 0;
        ipart++;
        if (ipart >= 100000000U) {
            cl_set_str(out, out_sz, neg ? "-1E8" : "1E8");
            return;
        }
    }
    if (ipart == 0 && fpart == 0) {
        cl_set_str(out, out_sz, "0");
        return;
    }
    if (neg && pos + 1 < out_sz) out[pos++] = '-';
    pos = cl_append_u32(out, out_sz, pos, ipart);
    pos = cl_append_frac(out, out_sz, pos, fpart, decimals);
    out[pos] = '\0';
}

/* =========================================================================
 * Bounded recursive-descent expression parser (+, -, *, /, (), E, Ans)
 * ========================================================================= */
static void cl_skip_ws(void)
{
    while (*g_p == ' ') g_p++;
}

static double cl_parse_expr(int depth);

static double cl_parse_number(void)
{
    double val = 0.0;
    int digits = 0;
    int frac = 0;
    while (*g_p >= '0' && *g_p <= '9') {
        val = val * 10.0 + (double)(*g_p - '0');
        digits++;
        g_p++;
    }
    if (*g_p == '.') {
        g_p++;
        while (*g_p >= '0' && *g_p <= '9') {
            val = val * 10.0 + (double)(*g_p - '0');
            digits++;
            frac++;
            g_p++;
        }
    }
    if (digits == 0) { g_p_err = 1; return 0.0; }

    int exp_s = 0;
    if (*g_p == 'E' || *g_p == 'e') {
        g_p++;
        int eneg = 0;
        if (*g_p == '-') { eneg = 1; g_p++; }
        else if (*g_p == '+') { g_p++; }
        int edig = 0, eval = 0;
        while (*g_p >= '0' && *g_p <= '9') {
            if (eval < 400) eval = eval * 10 + (*g_p - '0');
            edig++;
            g_p++;
        }
        if (edig == 0) { g_p_err = 1; return 0.0; }
        exp_s = eneg ? -eval : eval;
    }

    if (val != 0.0) {
        int te = exp_s - frac;
        if (te > 308) { g_p_err = 2; return 0.0; }
        if (te < -340) val = 0.0;
        else if (te > 0) val *= cl_pow10(te);
        else if (te < 0) {
            int e = -te;
            if (e > 308) { val /= cl_pow10(308); val /= cl_pow10(e - 308); }
            else val /= cl_pow10(e);
        }
    }
    return val;
}

static double cl_parse_primary(int depth)
{
    cl_skip_ws();
    if (depth >= CL_MAX_DEPTH) { g_p_err = 1; return 0.0; }

    if (*g_p == '+') {
        g_p++;
        return cl_parse_primary(depth + 1);
    }
    if (*g_p == '-') {
        g_p++;
        return -cl_parse_primary(depth + 1);
    }
    if (*g_p == '(') {
        g_p++;
        double v = cl_parse_expr(depth + 1);
        cl_skip_ws();
        if (*g_p == ')') g_p++;
        else { g_p_err = 1; return 0.0; }
        return v;
    }
    if (g_p[0] == 'A' && g_p[1] == 'n' && g_p[2] == 's') {
        g_p += 3;
        return g_ans;
    }
    return cl_parse_number();
}

static double cl_parse_term(int depth)
{
    double left = cl_parse_primary(depth);
    while (!g_p_err) {
        cl_skip_ws();
        char op = *g_p;
        if (op == '*' || op == '/') {
            g_p++;
            double right = cl_parse_primary(depth);
            if (g_p_err) return 0.0;
            if (op == '/') {
                if (right == 0.0) { g_p_err = 2; return 0.0; }
                left /= right;
            } else {
                left *= right;
            }
        } else if (op == '(' || (op == 'A' && g_p[1] == 'n' && g_p[2] == 's')) {
            double right = cl_parse_primary(depth);
            if (g_p_err) return 0.0;
            left *= right;
        } else {
            break;
        }
    }
    return left;
}

static double cl_parse_expr(int depth)
{
    double left = cl_parse_term(depth);
    while (!g_p_err) {
        cl_skip_ws();
        char op = *g_p;
        if (op == '+' || op == '-') {
            g_p++;
            double right = cl_parse_term(depth);
            if (g_p_err) return 0.0;
            left = (op == '+') ? (left + right) : (left - right);
        } else {
            break;
        }
    }
    return left;
}

/* Returns 0 = ok, 1 = Syntax ERROR, 2 = Math ERROR */
static int cl_eval_str(const char *s, double *out)
{
    g_p = s;
    g_p_err = 0;
    double v = cl_parse_expr(0);
    cl_skip_ws();
    if (!g_p_err && *g_p != '\0') g_p_err = 1;
    if (!g_p_err && !cl_is_finite(v)) g_p_err = 2;
    if (!g_p_err && out) *out = v;
    return g_p_err;
}

/* =========================================================================
 * Dot-Matrix & Minimal Indicator Rendering (No Grids, Bars, or Dividers)
 * ========================================================================= */
static const uint8_t *cl_find_dm_glyph(char ch)
{
    for (int i = 0; i < CL_DM_COUNT; i++) {
        if (CL_DM_FONT[i].ch == ch) return CL_DM_FONT[i].rows;
    }
    return CL_DM_FONT[0].rows;
}

static const uint8_t *cl_find_ind_glyph(char ch)
{
    for (int i = 0; i < CL_IND_COUNT; i++) {
        if (CL_IND_FONT[i].ch == ch) return CL_IND_FONT[i].rows;
    }
    return NULL;
}

static void cl_fill_px_rect(int x0, int y0, int w, int h, uint16_t color)
{
    uint16_t *vram = gint_vram;
    int x1 = x0 + w;
    int y1 = y0 + h;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > DWIDTH) x1 = DWIDTH;
    if (y1 > DHEIGHT) y1 = DHEIGHT;
    for (int y = y0; y < y1; y++) {
        uint16_t *row = &vram[y * DWIDTH];
        for (int x = x0; x < x1; x++) {
            row[x] = color;
        }
    }
}

static void cl_draw_ind_str(int x, int y, const char *s, uint16_t fg)
{
    uint16_t *vram = gint_vram;
    while (*s) {
        const uint8_t *rows = cl_find_ind_glyph(*s++);
        if (rows) {
            for (int ry = 0; ry < 9; ry++) {
                int py = y + ry;
                if (py < 0 || py >= DHEIGHT) continue;
                uint8_t bits = rows[ry];
                for (int rx = 0; rx < 6; rx++) {
                    int px = x + rx;
                    if (px < 0 || px >= DWIDTH) continue;
                    if (bits & (uint8_t)(0x20U >> rx)) {
                        vram[py * DWIDTH + px] = fg;
                    }
                }
            }
        }
        x += 7;
    }
}

static void cl_draw_dm_char(int x, int y, char ch, int dot, int pitch, uint16_t fg)
{
    const uint8_t *rows = cl_find_dm_glyph(ch);
    for (int ry = 0; ry < 7; ry++) {
        uint8_t bits = rows[ry];
        if (!bits) continue;
        int py = y + ry * pitch;
        for (int rx = 0; rx < 5; rx++) {
            if (bits & (uint8_t)(0x10U >> rx)) {
                cl_fill_px_rect(x + rx * pitch, py, dot, dot, fg);
            }
        }
    }
}

static void cl_draw_dm_str(int x, int y, const char *s, int dot, int pitch, int adv, uint16_t fg)
{
    while (*s) {
        cl_draw_dm_char(x, y, *s++, dot, pitch, fg);
        x += adv;
    }
}

static void cl_draw_lcd(void)
{
    uint16_t bg = g_app_warm_theme ? CL_COL_BG_WARM : CL_COL_BG_NORM;
    uint16_t fg = g_app_warm_theme ? CL_COL_FG_WARM : CL_COL_FG_NORM;

    /* Muted classic monochrome LCD (#8A9082 / 0x8C90) or warm dim (#1A1612 / 0x18A2) */
    dclear(bg);

    /* Minimal top indicators only (no header bar, no divider line) */
    cl_fill_px_rect(CL_LCD_X0 + 216, CL_LCD_Y0 + 8, 16, 15, fg);
    cl_draw_ind_str(CL_LCD_X0 + 221, CL_LCD_Y0 + 11, "D", bg);
    cl_draw_ind_str(CL_LCD_X0 + 286, CL_LCD_Y0 + 9, "Math", fg);

    /* Upper-left expression: window to last CL_MAX_VIS_BIG chars when long */
    const char *vis_expr = g_expr;
    int vis_len = g_expr_len;
    if (vis_len > CL_MAX_VIS_BIG) {
        vis_expr = g_expr + (vis_len - CL_MAX_VIS_BIG);
        vis_len = CL_MAX_VIS_BIG;
    }
    int ex = CL_LCD_X0 + 14;
    int ey = CL_LCD_Y0 + 38;
    cl_draw_dm_str(ex, ey, vis_expr, 4, 5, 29, fg);

    /* Blinking vertical cursor (2x34) when actively editing */
    if (!g_has_eval && g_cursor_on) {
        int cx = ex + vis_len * 29;
        if (cx + 2 <= CL_LCD_X1 - 6) {
            cl_fill_px_rect(cx, ey, 2, 34, fg);
        }
    }

    /* Bottom-right large dot-matrix result (auto-scale for > 11 chars) */
    if (g_res_disp[0] != '\0') {
        int rlen = (int)strlen(g_res_disp);
        int dot = 4, pitch = 5, adv = 29, gh = 34;
        if (rlen > CL_MAX_VIS_BIG) {
            dot = 3; pitch = 4; adv = 23; gh = 27;
        }
        int rw = rlen * adv - (adv - (5 * pitch - (pitch - dot)));
        int rx = CL_LCD_X1 - 14 - rw;
        if (rx < CL_LCD_X0 + 8) rx = CL_LCD_X0 + 8;
        int ry = CL_LCD_Y1 - 10 - gh;
        cl_draw_dm_str(rx, ry, g_res_disp, dot, pitch, adv, fg);
    }

    dupdate();
}

/* =========================================================================
 * State Reset, Input Helpers & Timer Callback
 * ========================================================================= */
static int cl_blink_cb(volatile int *flag)
{
    *flag = 1;
    return TIMER_CONTINUE;
}

static void cl_clear_buffers(void)
{
    g_expr[0] = '\0';
    g_expr_len = 0;
    g_res_disp[0] = '\0';
    g_tmp_res[0] = '\0';
    g_has_eval = 0;
    g_ans = 0.0;
    g_cursor_on = 1;
}

static void cl_push_str(const char *s)
{
    while (*s && g_expr_len + 1 < CL_INPUT_LEN) {
        g_expr[g_expr_len++] = *s++;
    }
    g_expr[g_expr_len] = '\0';
}

static void cl_do_poweroff_reset(void)
{
    g_app_unlocked = 0;
    g_app_reset = 1;
    g_acon_streak = 0;
    cl_clear_buffers();
    cl_draw_lcd();
    gint_poweroff(true);
}

static void cl_do_menu_reset(void)
{
    g_app_unlocked = 0;
    g_app_reset = 1;
    g_acon_streak = 0;
    cl_clear_buffers();
    cl_draw_lcd();
    gint_osmenu();
}

static void cl_handle_key_char(int key, int shift)
{
    int is_op = (key == KEY_ADD || key == KEY_SUB || key == KEY_MUL || key == KEY_DIV);
    int is_ans = (shift && key == KEY_NEG);
    int is_val = is_ans || key == KEY_0 || key == KEY_1 || key == KEY_2 ||
                 key == KEY_3 || key == KEY_4 || key == KEY_5 ||
                 key == KEY_6 || key == KEY_7 || key == KEY_8 ||
                 key == KEY_9 || key == KEY_DOT || key == KEY_NEG ||
                 key == KEY_LEFTP || key == KEY_RIGHTP || key == KEY_EXP;

    if (!is_op && !is_val) return;

    if (g_has_eval) {
        g_has_eval = 0;
        g_res_disp[0] = '\0';
        g_expr[0] = '\0';
        g_expr_len = 0;
        if (is_op) {
            cl_push_str("Ans");
        }
    }

    if (is_ans) {
        cl_push_str("Ans");
        return;
    }

    switch (key) {
    case KEY_0: cl_push_str("0"); break;
    case KEY_1: cl_push_str("1"); break;
    case KEY_2: cl_push_str("2"); break;
    case KEY_3: cl_push_str("3"); break;
    case KEY_4: cl_push_str("4"); break;
    case KEY_5: cl_push_str("5"); break;
    case KEY_6: cl_push_str("6"); break;
    case KEY_7: cl_push_str("7"); break;
    case KEY_8: cl_push_str("8"); break;
    case KEY_9: cl_push_str("9"); break;
    case KEY_DOT: cl_push_str("."); break;
    case KEY_ADD: cl_push_str("+"); break;
    case KEY_SUB:
    case KEY_NEG: cl_push_str("-"); break;
    case KEY_MUL: cl_push_str("*"); break;
    case KEY_DIV: cl_push_str("/"); break;
    case KEY_LEFTP:  cl_push_str("("); break;
    case KEY_RIGHTP: cl_push_str(")"); break;
    case KEY_EXP:    cl_push_str("E"); break;
    default: break;
    }
}

/*
 * Shared flat calculator loop.
 * overlay = 0 : locked start screen (returns 1 on LAUNCH_CODE+EXE, 0 on EXIT)
 * overlay = 1 : X,θ,T quick-switch overlay (returns 0 on resume, -1 on reset)
 */
static int cl_run_internal(int overlay)
{
    if (!overlay) {
        g_app_unlocked = 0;
        g_app_reset = 0;
        g_acon_streak = 0;
        cl_clear_buffers();
    } else {
        g_cursor_on = 1;
    }

    int tmr = timer_configure(TIMER_ANY, 500000, GINT_CALL(cl_blink_cb, &g_cl_timeout));
    if (tmr >= 0) timer_start(tmr);

    int ret = 0;
    for (;;) {
        cl_draw_lcd();

        g_cl_timeout = 0;
        key_event_t ev = getkey_opt(APP_GETKEY_OPTS, &g_cl_timeout);
        if (ev.type == KEYEV_NONE) {
            if (!g_has_eval) g_cursor_on = !g_cursor_on;
            continue;
        }
        if (ev.type != KEYEV_DOWN && ev.type != KEYEV_HOLD) continue;

        int k = ev.key;

        /* Clean session reset on SHIFT + AC/ON */
        if (ev.type == KEYEV_DOWN && k == KEY_ACON && (ev.shift || keydown(KEY_SHIFT))) {
            if (tmr >= 0) timer_stop(tmr);
            cl_do_poweroff_reset();
            if (overlay) {
                dclear(C_BLACK);
                dupdate();
                return -1;
            }
            /* Re-arm timer on locked start screen after power-on */
            tmr = timer_configure(TIMER_ANY, 500000, GINT_CALL(cl_blink_cb, &g_cl_timeout));
            if (tmr >= 0) timer_start(tmr);
            continue;
        }

        /* Clean session reset on MENU */
        if (ev.type == KEYEV_DOWN && k == KEY_MENU) {
            if (tmr >= 0) timer_stop(tmr);
            cl_do_menu_reset();
            if (overlay) {
                dclear(C_BLACK);
                dupdate();
                return -1;
            }
            tmr = timer_configure(TIMER_ANY, 500000, GINT_CALL(cl_blink_cb, &g_cl_timeout));
            if (tmr >= 0) timer_start(tmr);
            continue;
        }

        /* VARS -> Debounced warm low-contrast dim mode toggle inside calculator */
        if (k == KEY_VARS) {
            if (ev.type == KEYEV_DOWN) {
                app_wait_key_release(KEY_VARS);
                g_app_warm_theme = !g_app_warm_theme;
            }
            continue;
        }

        /* Second press on X,θ,T returns from overlay to preserved app screen */
        if (overlay && ev.type == KEYEV_DOWN && k == KEY_XOT) {
            app_wait_key_release(KEY_XOT);
            ret = 0;
            break;
        }

        g_cursor_on = 1;

        if (k == KEY_EXIT) {
            if (overlay) app_wait_key_release(KEY_EXIT);
            ret = 0;
            break;
        }
        if (k == KEY_ACON) {
            g_expr[0] = '\0';
            g_expr_len = 0;
            g_res_disp[0] = '\0';
            g_has_eval = 0;
            continue;
        }
        if (k == KEY_DEL) {
            if (g_has_eval) {
                g_has_eval = 0;
                g_res_disp[0] = '\0';
            } else if (g_expr_len > 0) {
                if (g_expr_len >= 3 &&
                    g_expr[g_expr_len - 3] == 'A' &&
                    g_expr[g_expr_len - 2] == 'n' &&
                    g_expr[g_expr_len - 1] == 's') {
                    g_expr_len -= 3;
                } else {
                    g_expr_len--;
                }
                g_expr[g_expr_len] = '\0';
            }
            continue;
        }
        if (k == KEY_EXE) {
            if (g_expr_len == 0) continue;

            if (!overlay && strcmp(g_expr, LAUNCH_CODE) == 0) {
                g_app_unlocked = 1;
                g_app_reset = 0;
                g_app_lang_ar = 0; /* Always default to English on open */
                g_acon_streak = 0;
                ret = 1;
                break;
            }

            double val = 0.0;
            int rc = cl_eval_str(g_expr, &val);
            if (rc == 0) {
                g_ans = val;
                cl_format_double(val, g_tmp_res, sizeof(g_tmp_res));
                cl_set_str(g_res_disp, sizeof(g_res_disp), g_tmp_res);
            } else if (rc == 2) {
                cl_set_str(g_res_disp, sizeof(g_res_disp), "Math ERROR");
            } else {
                cl_set_str(g_res_disp, sizeof(g_res_disp), "Syntax ERROR");
            }
            g_has_eval = 1;
            continue;
        }

        cl_handle_key_char(k, ev.shift);
    }

    if (tmr >= 0) timer_stop(tmr);
    dclear(C_BLACK);
    dupdate();
    return ret;
}

int calc_launcher_run(void)
{
    return cl_run_internal(0);
}

/* =========================================================================
 * Unified Global Key Handler (Non-Recursive, Debounced)
 * ========================================================================= */
int app_getkey(key_event_t *ev_out)
{
    if (g_app_reset) return -1;

    for (;;) {
        key_event_t ev = getkey_opt(APP_GETKEY_OPTS, NULL);
        if (ev.type != KEYEV_DOWN && ev.type != KEYEV_HOLD) continue;

        int k = ev.key;

        /* SHIFT + AC/ON -> Clean session reset + PowerOff */
        if (ev.type == KEYEV_DOWN && k == KEY_ACON && (ev.shift || keydown(KEY_SHIFT))) {
            cl_do_poweroff_reset();
            return -1;
        }

        /* MENU -> Clean session reset + OS main menu */
        if (ev.type == KEYEV_DOWN && k == KEY_MENU) {
            cl_do_menu_reset();
            return -1;
        }

        /* Track consecutive plain AC/ON presses (double AC/ON -> reset) */
        if (ev.type == KEYEV_DOWN) {
            if (k == KEY_ACON && !ev.shift) {
                g_acon_streak++;
                if (g_acon_streak >= 2) {
                    g_acon_streak = 0;
                    g_app_unlocked = 0;
                    g_app_reset = 1;
                    cl_clear_buffers();
                    return -1;
                }
            } else {
                g_acon_streak = 0;
            }
        }

        /* X,θ,T -> Debounced non-recursive quick switch to calc view */
        if (ev.type == KEYEV_DOWN && k == KEY_XOT) {
            if (!g_in_calc_overlay) {
                app_wait_key_release(KEY_XOT);
                g_in_calc_overlay = 1;
                int rc = cl_run_internal(1);
                g_in_calc_overlay = 0;
                if (rc < 0 || g_app_reset) return -1;
                return 0; /* Caller redraws exact saved screen & scroll */
            }
            continue;
        }

        /* OPTN -> Debounced EN <-> AR language toggle */
        if (ev.type == KEYEV_DOWN && k == KEY_OPTN) {
            app_wait_key_release(KEY_OPTN);
            g_app_lang_ar = !g_app_lang_ar;
            return 0;
        }

        /* VARS -> Debounced dark <-> warm low-contrast reading theme toggle */
        if (ev.type == KEYEV_DOWN && k == KEY_VARS) {
            app_wait_key_release(KEY_VARS);
            g_app_warm_theme = !g_app_warm_theme;
            return 0;
        }

        /* Absorb repeat presses on debounced toggle keys */
        if (ev.type == KEYEV_HOLD && (k == KEY_XOT || k == KEY_OPTN || k == KEY_VARS)) {
            continue;
        }

        if (ev_out) *ev_out = ev;
        return 1;
    }
}
