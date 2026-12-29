#include "calc_launcher.h"
#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/keycodes.h>
#include <gint/timer.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* =========================================================================
 * Casio ClassWiz Monochrome LCD Palette (exact RGB565 constants requested)
 * ========================================================================= */
#define CL_COL_BG       ((uint16_t)0xDF1B)  /* Soft greenish-gray #DCE2DC */
#define CL_COL_FG       ((uint16_t)0x10A2)  /* Deep charcoal/LCD  #111611 */
#define CL_COL_GRID     ((uint16_t)0x8CA1)  /* Muted gray grid    #8A948A */

/* 384x216 centered inside 396x224 fx-CG50 native VRAM */
#define CL_LCD_X0       6
#define CL_LCD_Y0       4
#define CL_LCD_W        384
#define CL_LCD_H        216
#define CL_LCD_X1       (CL_LCD_X0 + CL_LCD_W - 1)
#define CL_LCD_Y1       (CL_LCD_Y0 + CL_LCD_H - 1)

#define CL_TOP_BAR_H    18
#define CL_BODY_TOP     (CL_LCD_Y0 + CL_TOP_BAR_H)
#define CL_HIST_ROWS    4
#define CL_PAIR_H       40
#define CL_INPUT_LEN    42
#define CL_RES_LEN      28
#define CL_MAX_DEPTH    8

/* =========================================================================
 * Crisp 8x12 bold monospace bitmap font (zero external font dependencies)
 * ========================================================================= */
typedef struct {
    char ch;
    uint8_t rows[12];
} cl_glyph_t;

static const cl_glyph_t CL_FONT[] = {
    { ' ', { 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 } },
    { '0', { 0x00,0x3C,0x66,0x66,0x6E,0x76,0x66,0x66,0x66,0x3C,0x00,0x00 } },
    { '1', { 0x00,0x18,0x38,0x18,0x18,0x18,0x18,0x18,0x18,0x7E,0x00,0x00 } },
    { '2', { 0x00,0x3C,0x66,0x06,0x0C,0x18,0x30,0x60,0x66,0x7E,0x00,0x00 } },
    { '3', { 0x00,0x3C,0x66,0x06,0x1C,0x06,0x06,0x06,0x66,0x3C,0x00,0x00 } },
    { '4', { 0x00,0x0C,0x1C,0x2C,0x4C,0x4C,0x7E,0x0C,0x0C,0x0C,0x00,0x00 } },
    { '5', { 0x00,0x7E,0x60,0x60,0x7C,0x06,0x06,0x06,0x66,0x3C,0x00,0x00 } },
    { '6', { 0x00,0x1C,0x30,0x60,0x7C,0x66,0x66,0x66,0x66,0x3C,0x00,0x00 } },
    { '7', { 0x00,0x7E,0x66,0x06,0x0C,0x18,0x18,0x30,0x30,0x30,0x00,0x00 } },
    { '8', { 0x00,0x3C,0x66,0x66,0x3C,0x66,0x66,0x66,0x66,0x3C,0x00,0x00 } },
    { '9', { 0x00,0x3C,0x66,0x66,0x66,0x3E,0x06,0x0C,0x18,0x70,0x00,0x00 } },
    { '.', { 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00,0x00 } },
    { '+', { 0x00,0x00,0x00,0x18,0x18,0x7E,0x18,0x18,0x00,0x00,0x00,0x00 } },
    { '-', { 0x00,0x00,0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00,0x00,0x00 } },
    { '*', { 0x00,0x00,0x00,0x66,0x3C,0x18,0x3C,0x66,0x00,0x00,0x00,0x00 } },
    { '/', { 0x00,0x00,0x00,0x18,0x00,0x7E,0x00,0x18,0x00,0x00,0x00,0x00 } }, /* ÷ */
    { '(', { 0x00,0x0C,0x18,0x30,0x30,0x30,0x30,0x30,0x18,0x0C,0x00,0x00 } },
    { ')', { 0x00,0x30,0x18,0x0C,0x0C,0x0C,0x0C,0x0C,0x18,0x30,0x00,0x00 } },
    { '=', { 0x00,0x00,0x00,0x7E,0x00,0x00,0x7E,0x00,0x00,0x00,0x00,0x00 } },
    { ':', { 0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x18,0x18,0x00,0x00,0x00 } },
    { 'A', { 0x00,0x18,0x3C,0x66,0x66,0x7E,0x66,0x66,0x66,0x66,0x00,0x00 } },
    { 'C', { 0x00,0x3C,0x66,0x60,0x60,0x60,0x60,0x60,0x66,0x3C,0x00,0x00 } },
    { 'D', { 0x00,0x78,0x6C,0x66,0x66,0x66,0x66,0x66,0x6C,0x78,0x00,0x00 } },
    { 'E', { 0x00,0x7E,0x60,0x60,0x7C,0x60,0x60,0x60,0x60,0x7E,0x00,0x00 } },
    { 'I', { 0x00,0x3C,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x3C,0x00,0x00 } },
    { 'L', { 0x00,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x00,0x00 } },
    { 'M', { 0x00,0x66,0x7E,0x7E,0x66,0x66,0x66,0x66,0x66,0x66,0x00,0x00 } },
    { 'N', { 0x00,0x66,0x76,0x76,0x6E,0x6E,0x66,0x66,0x66,0x66,0x00,0x00 } },
    { 'O', { 0x00,0x3C,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00,0x00 } },
    { 'R', { 0x00,0x7C,0x66,0x66,0x7C,0x6C,0x66,0x66,0x66,0x66,0x00,0x00 } },
    { 'S', { 0x00,0x3C,0x66,0x60,0x3C,0x06,0x06,0x06,0x66,0x3C,0x00,0x00 } },
    { 'W', { 0x00,0x66,0x66,0x66,0x66,0x66,0x7E,0x7E,0x66,0x66,0x00,0x00 } },
    { 'Z', { 0x00,0x7E,0x06,0x0C,0x18,0x18,0x30,0x60,0x60,0x7E,0x00,0x00 } },
    { 'a', { 0x00,0x00,0x00,0x3C,0x06,0x3E,0x66,0x66,0x66,0x3E,0x00,0x00 } },
    { 'h', { 0x00,0x60,0x60,0x7C,0x66,0x66,0x66,0x66,0x66,0x66,0x00,0x00 } },
    { 'n', { 0x00,0x00,0x00,0x7C,0x66,0x66,0x66,0x66,0x66,0x66,0x00,0x00 } },
    { 'o', { 0x00,0x00,0x00,0x3C,0x66,0x66,0x66,0x66,0x66,0x3C,0x00,0x00 } },
    { 'r', { 0x00,0x00,0x00,0x5C,0x66,0x60,0x60,0x60,0x60,0x60,0x00,0x00 } },
    { 's', { 0x00,0x00,0x00,0x3E,0x60,0x3C,0x06,0x06,0x66,0x3C,0x00,0x00 } },
    { 't', { 0x00,0x30,0x30,0x7C,0x30,0x30,0x30,0x30,0x36,0x1C,0x00,0x00 } },
    { 'x', { 0x00,0x00,0x00,0x66,0x3C,0x18,0x18,0x3C,0x66,0x00,0x00,0x00 } },
    { 'y', { 0x00,0x00,0x00,0x66,0x66,0x66,0x3E,0x06,0x0C,0x78,0x00,0x00 } },
};

#define CL_GLYPH_COUNT ((int)(sizeof(CL_FONT) / sizeof(CL_FONT[0])))

/* =========================================================================
 * Static BSS state (strict SH-4A < 512 B stack rule)
 * ========================================================================= */
typedef struct {
    char expr[CL_INPUT_LEN];
    char res[CL_RES_LEN];
    int  has_res;
} cl_entry_t;

static cl_entry_t g_hist[CL_HIST_ROWS];
static int        g_hist_count = 0;
static char       g_input[CL_INPUT_LEN];
static int        g_input_len = 0;
static double     g_ans = 0.0;
static int        g_cursor_on = 1;
static volatile int g_cl_timeout = 0;
static char       g_res_buf[CL_RES_LEN];

/* Parser state in static BSS */
static const char *g_p = NULL;
static int         g_p_err = 0;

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
    else if (ipart >= 1000U)   { decimals = 3; scale = 1000U;    }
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
            /* Implicit multiplication like 2(3) or 2Ans */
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
 * Direct VRAM Monochrome ClassWiz LCD Drawing Helpers
 * ========================================================================= */
static const uint8_t *cl_find_glyph(char ch)
{
    for (int i = 0; i < CL_GLYPH_COUNT; i++) {
        if (CL_FONT[i].ch == ch) return CL_FONT[i].rows;
    }
    return CL_FONT[0].rows;
}

static void cl_draw_char(int x, int y, char ch, uint16_t fg)
{
    const uint8_t *rows = cl_find_glyph(ch);
    uint16_t *vram = gint_vram;
    for (int ry = 0; ry < 12; ry++) {
        int py = y + ry;
        if (py < 0 || py >= DHEIGHT) continue;
        uint8_t bits = rows[ry];
        if (!bits) continue;
        for (int rx = 0; rx < 8; rx++) {
            int px = x + rx;
            if (px < 0 || px >= DWIDTH) continue;
            if (bits & (uint8_t)(0x80U >> rx)) {
                vram[py * DWIDTH + px] = fg;
            }
        }
    }
}

static void cl_draw_str(int x, int y, const char *s, uint16_t fg)
{
    if (!s) return;
    while (*s) {
        cl_draw_char(x, y, *s++, fg);
        x += 9;
    }
}

static void cl_draw_str_right(int x_right, int y, const char *s, uint16_t fg)
{
    if (!s) return;
    int len = (int)strlen(s);
    int x = x_right - len * 9;
    if (x < CL_LCD_X0 + 6) x = CL_LCD_X0 + 6;
    cl_draw_str(x, y, s, fg);
}

static void cl_draw_badge(int x, int y, const char *txt)
{
    int len = (int)strlen(txt);
    int w = len * 9 + 4;
    drect(x, y, x + w, y + 13, CL_COL_FG);
    cl_draw_str(x + 2, y + 1, txt, CL_COL_BG);
}

static void cl_draw_lcd(void)
{
    /* Soft greenish-gray ClassWiz LCD fill & crisp outer border (384x216) */
    dclear(CL_COL_BG);
    drect(CL_LCD_X0, CL_LCD_Y0, CL_LCD_X1, CL_LCD_Y0, CL_COL_FG);
    drect(CL_LCD_X0, CL_LCD_Y1, CL_LCD_X1, CL_LCD_Y1, CL_COL_FG);
    drect(CL_LCD_X0, CL_LCD_Y0, CL_LCD_X0, CL_LCD_Y1, CL_COL_FG);
    drect(CL_LCD_X1, CL_LCD_Y0, CL_LCD_X1, CL_LCD_Y1, CL_COL_FG);

    /* Top ClassWiz indicator bar with inverted badges */
    drect(CL_LCD_X0 + 1, CL_LCD_Y0 + 1, CL_LCD_X1 - 1, CL_BODY_TOP - 1, CL_COL_BG);
    cl_draw_badge(CL_LCD_X0 + 5, CL_LCD_Y0 + 2, "D");
    cl_draw_badge(CL_LCD_X0 + 24, CL_LCD_Y0 + 2, "Math");
    cl_draw_badge(CL_LCD_X0 + 69, CL_LCD_Y0 + 2, "DEC");
    drect(CL_LCD_X0, CL_BODY_TOP, CL_LCD_X1, CL_BODY_TOP, CL_COL_FG);

    /* Subtle horizontal & vertical LCD grid lines (#8A948A / 0x8CA1) */
    for (int i = 0; i < CL_HIST_ROWS; i++) {
        int gy = CL_BODY_TOP + 1 + (i + 1) * CL_PAIR_H;
        if (gy < CL_LCD_Y1 - 2) {
            drect(CL_LCD_X0 + 2, gy, CL_LCD_X1 - 2, gy, CL_COL_GRID);
        }
    }
    /* Faint vertical column hairlines for authentic ClassWiz matrix feel */
    for (int gx = CL_LCD_X0 + 64; gx < CL_LCD_X1 - 10; gx += 64) {
        for (int gy = CL_BODY_TOP + 3; gy < CL_LCD_Y1 - 2; gy += 4) {
            gint_vram[gy * DWIDTH + gx] = CL_COL_GRID;
        }
    }

    /* Render history entries (max 3 above active input line) */
    int vis_hist = (g_hist_count > 3) ? 3 : g_hist_count;
    int start_idx = g_hist_count - vis_hist;
    for (int r = 0; r < vis_hist; r++) {
        const cl_entry_t *e = &g_hist[start_idx + r];
        int ry = CL_BODY_TOP + 4 + r * CL_PAIR_H;
        cl_draw_str(CL_LCD_X0 + 7, ry, e->expr, CL_COL_FG);
        if (e->has_res) {
            /* Inverted subtle result box on active-most last result */
            if (r == vis_hist - 1 && g_input_len == 0) {
                int rw = (int)strlen(e->res) * 9 + 8;
                int bx0 = CL_LCD_X1 - 6 - rw;
                if (bx0 < CL_LCD_X0 + 6) bx0 = CL_LCD_X0 + 6;
                drect(bx0, ry + 17, CL_LCD_X1 - 6, ry + 32, CL_COL_FG);
                cl_draw_str_right(CL_LCD_X1 - 10, ry + 19, e->res, CL_COL_BG);
            } else {
                cl_draw_str_right(CL_LCD_X1 - 10, ry + 19, e->res, CL_COL_FG);
            }
        }
    }

    /* Active input line (bottom row of matrix, left-aligned + blinking block cursor) */
    int in_row = (vis_hist < 3) ? vis_hist : 3;
    int iy = CL_BODY_TOP + 8 + in_row * CL_PAIR_H;
    cl_draw_str(CL_LCD_X0 + 7, iy, g_input, CL_COL_FG);

    if (g_cursor_on) {
        int cx = CL_LCD_X0 + 7 + g_input_len * 9;
        if (cx + 7 < CL_LCD_X1 - 4) {
            drect(cx, iy, cx + 7, iy + 12, CL_COL_FG);
        }
    }

    dupdate();
}

/* =========================================================================
 * Input Helpers & Timer Callback
 * ========================================================================= */
static int cl_blink_cb(volatile int *flag)
{
    *flag = 1;
    return TIMER_CONTINUE;
}

static void cl_push_str(const char *s)
{
    while (*s && g_input_len + 1 < CL_INPUT_LEN) {
        g_input[g_input_len++] = *s++;
    }
    g_input[g_input_len] = '\0';
}

static void cl_push_hist(const char *expr, const char *res, int has_res)
{
    if (g_hist_count < CL_HIST_ROWS) {
        cl_set_str(g_hist[g_hist_count].expr, CL_INPUT_LEN, expr);
        cl_set_str(g_hist[g_hist_count].res, CL_RES_LEN, res);
        g_hist[g_hist_count].has_res = has_res;
        g_hist_count++;
    } else {
        for (int i = 0; i < CL_HIST_ROWS - 1; i++) {
            g_hist[i] = g_hist[i + 1];
        }
        cl_set_str(g_hist[CL_HIST_ROWS - 1].expr, CL_INPUT_LEN, expr);
        cl_set_str(g_hist[CL_HIST_ROWS - 1].res, CL_RES_LEN, res);
        g_hist[CL_HIST_ROWS - 1].has_res = has_res;
    }
}

static void cl_reset_session(void)
{
    g_hist_count = 0;
    g_input[0] = '\0';
    g_input_len = 0;
    g_ans = 0.0;
    g_cursor_on = 1;
    memset(g_hist, 0, sizeof(g_hist));
}

static void cl_handle_key_char(int key, int shift)
{
    if (shift && key == KEY_NEG) {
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

int calc_launcher_run(void)
{
    cl_reset_session();

    int tmr = timer_configure(TIMER_ANY, 500000, GINT_CALL(cl_blink_cb, &g_cl_timeout));
    if (tmr >= 0) timer_start(tmr);

    int ret = 0;
    for (;;) {
        cl_draw_lcd();

        g_cl_timeout = 0;
        key_event_t ev = getkey_opt(GETKEY_DEFAULT | GETKEY_REP_ARROWS, &g_cl_timeout);
        if (ev.type == KEYEV_NONE) {
            g_cursor_on = !g_cursor_on;
            continue;
        }
        if (ev.type != KEYEV_DOWN && ev.type != KEYEV_HOLD) continue;

        g_cursor_on = 1;
        int k = ev.key;

        if (k == KEY_EXIT) {
            ret = 0;
            break;
        }
        if (k == KEY_ACON) {
            g_input[0] = '\0';
            g_input_len = 0;
            continue;
        }
        if (k == KEY_DEL) {
            if (g_input_len > 0) {
                /* Backspace full "Ans" token cleanly */
                if (g_input_len >= 3 &&
                    g_input[g_input_len - 3] == 'A' &&
                    g_input[g_input_len - 2] == 'n' &&
                    g_input[g_input_len - 1] == 's') {
                    g_input_len -= 3;
                } else {
                    g_input_len--;
                }
                g_input[g_input_len] = '\0';
            }
            continue;
        }
        if (k == KEY_EXE) {
            if (g_input_len == 0) continue;

            /* Mode Switch Trigger: exact LAUNCH_CODE ("07") unlocks the main app */
            if (strcmp(g_input, LAUNCH_CODE) == 0) {
                ret = 1;
                break;
            }

            double val = 0.0;
            int rc = cl_eval_str(g_input, &val);
            if (rc == 0) {
                g_ans = val;
                cl_format_double(val, g_res_buf, sizeof(g_res_buf));
            } else if (rc == 2) {
                cl_set_str(g_res_buf, sizeof(g_res_buf), "Math ERROR");
            } else {
                cl_set_str(g_res_buf, sizeof(g_res_buf), "Syntax ERROR");
            }
            cl_push_hist(g_input, g_res_buf, 1);
            g_input[0] = '\0';
            g_input_len = 0;
            continue;
        }

        cl_handle_key_char(k, ev.shift);
    }

    if (tmr >= 0) timer_stop(tmr);
    /* Clear screen cleanly before handing control back to the original app */
    dclear(C_BLACK);
    dupdate();
    return ret;
}
