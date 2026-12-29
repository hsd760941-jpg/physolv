#include "calc_launcher.h"
#include "cards.h"
#include "config.h"
#include "formulas.h"
#include "numfmt.h"
#include "render.h"
#include "units.h"
#include <gint/display.h>
#include <gint/keyboard.h>
#include <stdio.h>
#include <string.h>

typedef enum {
    RES_NONE = 0,
    RES_OK   = 1,
    RES_ERR  = 2,
} res_state_t;

typedef struct {
    char inputs[MAX_VARS][MAX_INPUT_LEN];
    int focus;
    res_state_t state;
    int solved_var;
    char res_val[32];
    char res_msg[96];
} solver_t;

/* Display order across chapters (Ch1..Ch9) while preserving formula IDs 0..26 */
static const int MENU_ORDER[FORMULA_COUNT] = {
    0, 1, 21, 22, 2, 3,
    4, 5, 25,
    6, 7, 8, 9,
    10, 23,
    11, 12,
    13, 14, 24,
    15,
    16, 17,
    18, 26, 19, 20
};

/* English lookup tables keeping formulas.h/.c and unit tests untouched */
typedef struct {
    const char *chapter_en;
    const char *name_en;
    const char *vars_en[MAX_VARS];
} formula_en_t;

static const formula_en_t FORMULAS_EN[FORMULA_COUNT] = {
    { "Ch1", "Pressure",         { "Pressure", "Force",    "Area",     "",        "",   ""   } },
    { "Ch1", "Boyle's Law",      { "Press. 1", "Vol. 1",   "Press. 2", "Vol. 2",  "",   ""   } },
    { "Ch1", "Pascal's Law",     { "Force 1",  "Area 1",   "Force 2",  "Area 2",  "",   ""   } },
    { "Ch1", "Buoyant Force",    { "Buoyancy", "Wt. Air",  "Wt. Water","",        "",   ""   } },
    { "Ch2", "Hooke's Law",      { "Force",    "Spring k", "Stretch",  "",        "",   ""   } },
    { "Ch2", "Wave Period",      { "Period",   "Wavelen.", "Speed",    "",        "",   ""   } },
    { "Ch3", "Echo Distance",    { "Distance", "Sound v",  "Total t",  "",        "",   ""   } },
    { "Ch3", "Wave Speed",       { "Speed",    "Wavelen.", "Freq.",    "",        "",   ""   } },
    { "Ch3", "Doppler (Appr.)",  { "Obs. f",   "Src. f",   "Sound v",  "Src. v",  "",   ""   } },
    { "Ch3", "Open Resonance",   { "Res. f",   "Harmonic", "Fund. f",  "",        "",   ""   } },
    { "Ch4", "Illuminance",      { "Illum.",   "Flux P",   "Dist. r",  "",        "",   ""   } },
    { "Ch5", "Mirror Focal",     { "Focal f",  "Radius r", "",         "",        "",   ""   } },
    { "Ch5-6", "Mirror/Lens",    { "Focal f",  "Obj. do",  "Img. di",  "",        "",   ""   } },
    { "Ch6", "Magnification",    { "Img. hi",  "Obj. ho",  "Img. di",  "Obj. do", "",   ""   } },
    { "Ch6", "Refract. Index",   { "Index n",  "Light v",  "",         "",        "",   ""   } },
    { "Ch7", "Young's Slits",    { "Wavelen.", "Fringe x", "Slit d",   "Screen L","",   ""   } },
    { "Ch8", "Charge Quant.",    { "Charge q", "Electrons","",         "",        "",   ""   } },
    { "Ch8", "Coulomb's Law",    { "Force F",  "Charge 1", "Charge 2", "Dist. r", "",   ""   } },
    { "Ch9", "Electric Field",   { "Field E",  "Force F",  "Charge q", "",        "",   ""   } },
    { "Ch9", "Work & Voltage",   { "Work W",   "Charge q", "Voltage",  "",        "",   ""   } },
    { "Ch9", "Capacitance",      { "Cap. C",   "Charge q", "Voltage",  "",        "",   ""   } },
    { "Ch1", "Combined Gas",     { "P1",       "V1",       "T1",       "P2",      "V2", "T2" } },
    { "Ch1", "Ideal Gas Law",    { "Pressure", "Volume",   "Moles n",  "Temp. T", "",   ""   } },
    { "Ch4", "Malus's Law",      { "Int. I1",  "Int. I2",  "Angle",    "",        "",   ""   } },
    { "Ch6", "Snell's Law",      { "Index n1", "Inc. th1", "Index n2", "Ref. th2","",   ""   } },
    { "Ch2", "Pendulum Period",  { "Period",   "Length",   "Gravity",  "",        "",   ""   } },
    { "Ch9", "Point Charge E",   { "Field E",  "Charge q", "Dist. r",  "",        "",   ""   } },
};

static const char *f_chap(const formula_t *f)
{
    return app_is_arabic() ? f->chapter_ar : FORMULAS_EN[f->id].chapter_en;
}

static const char *f_name(const formula_t *f)
{
    return app_is_arabic() ? f->name_ar : FORMULAS_EN[f->id].name_en;
}

static const char *f_var(const formula_t *f, int idx)
{
    return app_is_arabic() ? f->vars[idx].ar_label : FORMULAS_EN[f->id].vars_en[idx];
}

/* All mutable state & scratch buffers live in static BSS (SH-4A < 512 B stack rule). */
static solver_t g_solver;
static double   g_vals[MAX_VARS];
static char     g_hdr_ar[96];
static char     g_hdr_num[24];
static char     g_top_ar[96];
static char     g_ans_line[80];
static char     g_label[96];
static char     g_uc_in[MAX_INPUT_LEN];
static char     g_uc_out[32];
static char     g_uc_line[80];

static void field_toggle_sign(char *buf)
{
    size_t len = strlen(buf);
    /* If cursor is immediately after 'E', append '-' for negative exponent */
    if (len > 0 && buf[len - 1] == 'E') {
        if (len + 1 < MAX_INPUT_LEN) {
            buf[len] = '-';
            buf[len + 1] = '\0';
        }
        return;
    }
    if (len > 0 && buf[0] == '-') {
        memmove(buf, buf + 1, len);
    } else if (len + 1 < MAX_INPUT_LEN) {
        memmove(buf + 1, buf, len + 1);
        buf[0] = '-';
    }
}

static void field_append_char(char *buf, char ch)
{
    size_t len = strlen(buf);
    if (len + 1 >= MAX_INPUT_LEN) return;

    if (ch == '.') {
        /* Reject second dot or dot in exponent */
        if (strchr(buf, '.') != NULL || strchr(buf, 'E') != NULL) return;
        if (len == 0 || (len == 1 && buf[0] == '-')) {
            if (len + 2 >= MAX_INPUT_LEN) return;
            buf[len++] = '0';
        }
    } else if (ch == 'E') {
        if (strchr(buf, 'E') != NULL) return;
        if (len == 0 || (len == 1 && buf[0] == '-')) {
            if (len + 2 >= MAX_INPUT_LEN) return;
            buf[len++] = '1';
        }
    }

    buf[len++] = ch;
    buf[len] = '\0';
}

static int key_to_conv_idx(int key)
{
    switch (key) {
    case KEY_1: return 0;
    case KEY_2: return 1;
    case KEY_3: return 2;
    case KEY_4: return 3;
    case KEY_5: return 4;
    case KEY_6: return 5;
    case KEY_7: return 6;
    case KEY_8: return 7;
    case KEY_9: return 8;
    case KEY_0: return 9; /* 10) uF -> F */
    default:    return -1;
    }
}

static void set_cstr(char *dst, size_t dst_sz, const char *src)
{
    size_t i = 0;
    if (src) {
        while (src[i] != '\0' && i + 1 < dst_sz) {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = '\0';
}

static void cat_cstr(char *dst, size_t dst_sz, const char *src)
{
    size_t pos = strlen(dst);
    size_t i = 0;
    if (src) {
        while (src[i] != '\0' && pos + 1 < dst_sz) {
            dst[pos++] = src[i++];
        }
    }
    dst[pos] = '\0';
}

/* Inline Unit Converter Popup (triggered by F5 inside any solver input field).
   Returns 1 if a conversion was applied to field_buf, 0 if cancelled. */
static int unit_popup_run(char *field_buf)
{
    double cur_val = 0.0;
    if (!parse_double(field_buf, &cur_val)) {
        g_solver.state = RES_ERR;
        set_cstr(g_solver.res_msg, sizeof(g_solver.res_msg),
                 app_is_arabic() ? "أدخل رقماً في الحقل أولاً للتحويل" : "Enter a number first to convert");
        return 0;
    }

    int sel = 0;
    int top = 0;
    const int vis = 9;
    const int max_top = (UNIT_CONV_COUNT > vis) ? (UNIT_CONV_COUNT - vis) : 0;
    for (;;) {
        if (sel < top) top = sel;
        if (sel >= top + vis) top = sel - vis + 1;
        if (top < 0) top = 0;
        if (top > max_top) top = max_top;

        /* Draw compact dark-mode popup overlay (x=20..376, y=10..204) */
        const int px0 = 20, py0 = 10, px1 = 376, py1 = 204;
        r_draw_box(px0, py0, px1, py1, COL_BG_BAR, COL_CYAN);

        /* Popup header bar */
        drect(px0 + 1, py0 + 1, px1 - 1, py0 + 23, COL_HDR_BLUE);
        drect(px0 + 1, py0 + 23, px1 - 1, py0 + 23, COL_HDR_BORDER);

        double prev = 0.0;
        if (unit_convert(sel, cur_val, &prev)) {
            format_double(prev, g_uc_out, sizeof(g_uc_out));
        } else {
            set_cstr(g_uc_out, sizeof(g_uc_out), "ERR");
        }
        set_cstr(g_uc_line, sizeof(g_uc_line), field_buf);
        cat_cstr(g_uc_line, sizeof(g_uc_line), " -> ");
        cat_cstr(g_uc_line, sizeof(g_uc_line), g_uc_out);
        r_draw_ascii(px0 + 8, py0 + 4, g_uc_line, COL_RES_TEXT);

        const char *ptitle = app_is_arabic() ? "محوّل الوحدات" : "Unit Converter";
        r_draw_text_box(px0 + 190, px1 - 8, py0 + 3,
                        ptitle, strlen(ptitle), COL_TEXT, py0, py0 + 23, app_is_arabic() ? 2 : 1);

        /* Scrollable 9-row viewport over all UNIT_CONV_COUNT conversions */
        for (int r = 0; r < vis; r++) {
            int i = top + r;
            if (i >= UNIT_CONV_COUNT) break;
            int ry = py0 + 27 + r * 18;
            int active = (i == sel);
            if (active) {
                drect(px0 + 4, ry, px1 - 8, ry + 16, COL_SEL_GREEN);
                drect(px0 + 4, ry, px0 + 6, ry + 16, COL_SEL_BORDER);
            }
            r_draw_ascii(px0 + 12, ry, UNIT_CONVS[i].label,
                         active ? COL_TEXT : COL_TEXT_DIM);

            int fw = r_measure_ascii(UNIT_CONVS[i].factor_txt);
            r_draw_ascii(px1 - 14 - fw, ry, UNIT_CONVS[i].factor_txt,
                         active ? COL_GOLD : COL_CYAN);
        }
        if (max_top > 0) {
            int bar_y = py0 + 27;
            int bar_h = vis * 18;
            drect(px1 - 6, bar_y, px1 - 4, bar_y + bar_h - 1, COL_SCROLL_TRK);
            int th_h = (bar_h * vis) / UNIT_CONV_COUNT;
            if (th_h < 14) th_h = 14;
            int th_y = bar_y + (top * (bar_h - th_h)) / max_top;
            drect(px1 - 6, th_y, px1 - 4, th_y + th_h - 1, COL_SCROLL_THB);
        }

        r_draw_fkeybar("", "", "", "", "Cancel", "Apply");
        dupdate();

        key_event_t ev;
        int grc = app_getkey(&ev);
        if (grc < 0) return 0;
        if (grc == 0) continue;

        if (ev.key == KEY_EXIT || ev.key == KEY_F5) {
            return 0;
        }
        if (ev.key == KEY_UP) {
            sel = (sel + UNIT_CONV_COUNT - 1) % UNIT_CONV_COUNT;
            continue;
        }
        if (ev.key == KEY_DOWN) {
            sel = (sel + 1) % UNIT_CONV_COUNT;
            continue;
        }

        int d_idx = key_to_conv_idx(ev.key);
        if (d_idx >= 0) {
            sel = d_idx;
            if (unit_convert_str(sel, field_buf, g_uc_out, sizeof(g_uc_out))) {
                set_cstr(field_buf, MAX_INPUT_LEN, g_uc_out);
                return 1;
            }
            return 0;
        }

        if (ev.key == KEY_EXE || ev.key == KEY_F6) {
            if (unit_convert_str(sel, field_buf, g_uc_out, sizeof(g_uc_out))) {
                set_cstr(field_buf, MAX_INPUT_LEN, g_uc_out);
                return 1;
            }
            return 0;
        }
    }
}

/* Standalone Unit Converter screen (triggered by F5 from the main menu). */
static void unit_standalone_run(void)
{
    g_uc_in[0] = '\0';
    int sel = 0;
    int top = 0;
    const int vis_rows = 6;
    const int max_top = UNIT_CONV_COUNT - vis_rows;

    for (;;) {
        if (sel < top) top = sel;
        if (sel >= top + vis_rows) top = sel - vis_rows + 1;
        if (top < 0) top = 0;
        if (top > max_top) top = max_top;

        r_clear();
        r_draw_header(app_is_arabic() ? "محوّل الوحدات الفوري" : "Unit Converter", "UNITS");

        /* Input bar */
        r_draw_box(8, 26, 232, 47, COL_INPUT_ACT, COL_INPUT_FOCUS);
        if (g_uc_in[0] == '\0') {
            r_draw_ascii(14, 29, "?", COL_GOLD);
        } else {
            int cx = r_draw_ascii(14, 29, g_uc_in, COL_TEXT);
            if (cx < 224) drect(cx + 1, 30, cx + 2, 43, COL_CYAN);
        }
        const char *in_lbl = app_is_arabic() ? "القيمة المدخلة" : "Input Value";
        r_draw_text_box(240, SCREEN_W - 8, 29,
                        in_lbl, strlen(in_lbl), COL_TEXT, 24, 49, app_is_arabic() ? 2 : 1);

        /* Scrollable list of the 9 conversions */
        const int list_top = 51;
        const int row_h = 18;
        for (int r = 0; r < vis_rows; r++) {
            int idx = top + r;
            if (idx >= UNIT_CONV_COUNT) break;
            int y = list_top + r * row_h;
            int active = (idx == sel);
            if (active) {
                drect(6, y, SCREEN_W - 9, y + row_h - 1, COL_SEL_GREEN);
                drect(6, y, 8, y + row_h - 1, COL_SEL_BORDER);
            }
            r_draw_ascii(14, y + 1, UNIT_CONVS[idx].label,
                         active ? COL_TEXT : COL_TEXT_DIM);

            int fw = r_measure_ascii(UNIT_CONVS[idx].factor_txt);
            r_draw_ascii(SCREEN_W - 14 - fw, y + 1, UNIT_CONVS[idx].factor_txt,
                         active ? COL_GOLD : COL_CYAN);
        }
        if (max_top > 0) {
            r_draw_scrollbar(top, max_top, list_top, vis_rows * row_h);
        }

        /* Live green result box */
        int ok = unit_convert_str(sel, g_uc_in, g_uc_out, sizeof(g_uc_out));
        if (ok) {
            r_draw_box(8, 163, SCREEN_W - 8, 201, COL_RES_BG, COL_RES_BORDER);
            set_cstr(g_uc_line, sizeof(g_uc_line), g_uc_in);
            cat_cstr(g_uc_line, sizeof(g_uc_line), " ");
            cat_cstr(g_uc_line, sizeof(g_uc_line), UNIT_CONVS[sel].from_u);
            cat_cstr(g_uc_line, sizeof(g_uc_line), " = ");
            cat_cstr(g_uc_line, sizeof(g_uc_line), g_uc_out);
            cat_cstr(g_uc_line, sizeof(g_uc_line), " ");
            cat_cstr(g_uc_line, sizeof(g_uc_line), UNIT_CONVS[sel].to_u);
            int lw = r_measure_ascii(g_uc_line);
            int lx = (SCREEN_W - lw) / 2;
            if (lx < 14) lx = 14;
            r_draw_ascii(lx, 174, g_uc_line, COL_RES_TEXT);
        } else {
            r_draw_box(8, 163, SCREEN_W - 8, 201, COL_BG_BAR, COL_BORDER);
            const char *hint = app_is_arabic()
                ? "أدخل رقماً للتحويل الفوري — 1..9 لاختيار التحويل"
                : "Type value to convert - Up/Down to select";
            r_draw_text_box(14, SCREEN_W - 14, 174,
                            hint, strlen(hint), COL_TEXT_DIM, 163, 201, app_is_arabic() ? 2 : 1);
        }

        r_draw_fkeybar("Clr", "(-)", "E", "", "Back", "Copy");
        dupdate();

        key_event_t ev;
        int grc = app_getkey(&ev);
        if (grc < 0) return;
        if (grc == 0) continue;

        size_t len = strlen(g_uc_in);
        switch (ev.key) {
        case KEY_EXIT:
        case KEY_F5:
            return;
        case KEY_UP:
            sel = (sel + UNIT_CONV_COUNT - 1) % UNIT_CONV_COUNT;
            break;
        case KEY_DOWN:
            sel = (sel + 1) % UNIT_CONV_COUNT;
            break;
        case KEY_F1:
        case KEY_ACON:
            g_uc_in[0] = '\0';
            break;
        case KEY_DEL:
            if (len > 0) g_uc_in[len - 1] = '\0';
            break;
        case KEY_0: field_append_char(g_uc_in, '0'); break;
        case KEY_1: field_append_char(g_uc_in, '1'); break;
        case KEY_2: field_append_char(g_uc_in, '2'); break;
        case KEY_3: field_append_char(g_uc_in, '3'); break;
        case KEY_4: field_append_char(g_uc_in, '4'); break;
        case KEY_5: field_append_char(g_uc_in, '5'); break;
        case KEY_6: field_append_char(g_uc_in, '6'); break;
        case KEY_7: field_append_char(g_uc_in, '7'); break;
        case KEY_8: field_append_char(g_uc_in, '8'); break;
        case KEY_9: field_append_char(g_uc_in, '9'); break;
        case KEY_DOT: field_append_char(g_uc_in, '.'); break;
        case KEY_NEG:
        case KEY_SUB:
        case KEY_F2:
            field_toggle_sign(g_uc_in);
            break;
        case KEY_EXP:
        case KEY_F3:
            field_append_char(g_uc_in, 'E');
            break;
        case KEY_F6:
        case KEY_EXE:
            if (unit_convert_str(sel, g_uc_in, g_uc_out, sizeof(g_uc_out))) {
                set_cstr(g_uc_in, sizeof(g_uc_in), g_uc_out);
            }
            break;
        default:
            break;
        }
    }
}

static int count_empty_fields(const solver_t *s, int var_count, int *last_empty)
{
    int empty = 0;
    *last_empty = -1;
    for (int i = 0; i < var_count; i++) {
        if (s->inputs[i][0] == '\0') {
            empty++;
            *last_empty = i;
        }
    }
    return empty;
}

static void solver_compute(solver_t *s, const formula_t *f)
{
    int unknown = -1;
    int empty = count_empty_fields(s, f->var_count, &unknown);
    int use_default_g = 0;

    if (f->id == FID_PENDULUM && empty == 2 && s->inputs[2][0] == '\0') {
        use_default_g = 1;
        unknown = (s->inputs[0][0] == '\0') ? 0 : 1;
    } else if (empty == 0) {
        s->state = RES_ERR;
        set_cstr(s->res_msg, sizeof(s->res_msg),
                 app_is_arabic() ? "اترك متغيراً واحداً فارغاً (?) للحساب" : "Leave one field blank (?) to solve");
        return;
    } else if (empty > 1) {
        s->state = RES_ERR;
        if (app_is_arabic()) {
            snprintf(s->res_msg, sizeof(s->res_msg), "أدخل %d قيم واترك مجهولاً واحداً فقط", f->var_count - 1);
        } else {
            snprintf(s->res_msg, sizeof(s->res_msg), "Enter %d values, leave 1 blank", f->var_count - 1);
        }
        return;
    }

    for (int i = 0; i < f->var_count; i++) {
        g_vals[i] = 0.0;
        if (i == unknown) continue;
        if (use_default_g && i == 2) {
            g_vals[i] = PHYS_G_DEFAULT;
            continue;
        }
        if (!parse_double(s->inputs[i], &g_vals[i])) {
            s->state = RES_ERR;
            s->focus = i;
            if (app_is_arabic()) {
                snprintf(s->res_msg, sizeof(s->res_msg), "قيمة غير صالحة للمتغير %s", f->vars[i].sym);
            } else {
                snprintf(s->res_msg, sizeof(s->res_msg), "Invalid number for %s", f->vars[i].sym);
            }
            return;
        }
    }

    double ans = 0.0;
    int rc = formula_solve(f->id, g_vals, unknown, &ans);
    if (rc == SOLVE_ERR_DIV0) {
        s->state = RES_ERR;
        set_cstr(s->res_msg, sizeof(s->res_msg),
                 app_is_arabic() ? "خطأ رياضي: القسمة على صفر" : "Math error: division by zero");
        return;
    }
    if (rc == SOLVE_ERR_DOM) {
        s->state = RES_ERR;
        set_cstr(s->res_msg, sizeof(s->res_msg),
                 app_is_arabic() ? "خطأ رياضي: جذر لعدد سالب" : "Math error: negative sqrt");
        return;
    }
    if (rc == SOLVE_ERR_TIR) {
        s->state = RES_ERR;
        set_cstr(s->res_msg, sizeof(s->res_msg),
                 app_is_arabic() ? "انعكاس كلي داخلي!" : "Total internal reflection!");
        return;
    }
    if (rc == SOLVE_ERR_MALUS) {
        s->state = RES_ERR;
        set_cstr(s->res_msg, sizeof(s->res_msg),
                 app_is_arabic() ? "خطأ رياضي: 0 <= I2/I1 <= 1" : "Error: 0 <= I2/I1 <= 1");
        return;
    }
    if (rc != SOLVE_OK) {
        s->state = RES_ERR;
        set_cstr(s->res_msg, sizeof(s->res_msg),
                 app_is_arabic() ? "خطأ رياضي" : "Math error");
        return;
    }

    format_double(ans, s->res_val, sizeof(s->res_val));
    s->solved_var = unknown;
    s->state = RES_OK;
}

static void solver_draw(const solver_t *s, const formula_t *f, int menu_pos)
{
    r_clear();

    int dir = app_is_arabic() ? 2 : 1;
    snprintf(g_hdr_ar, sizeof(g_hdr_ar), "[%s] %s", f_chap(f), f_name(f));
    snprintf(g_hdr_num, sizeof(g_hdr_num), "#%d/%d", menu_pos + 1, FORMULA_COUNT);
    r_draw_header(g_hdr_ar, g_hdr_num);

    /* Blue/cyan LTR formula display box */
    r_draw_box(8, EQ_TOP, SCREEN_W - 8, EQ_BOTTOM, COL_EQ_BG, COL_EQ_BORDER);
    int eq_w = r_measure_ascii(f->eq_ltr);
    int eq_x = (SCREEN_W - eq_w) / 2;
    if (eq_x < 12) eq_x = 12;
    r_draw_ascii(eq_x, EQ_TOP + 3, f->eq_ltr, COL_EQ_TEXT);

    /* Variable input rows */
    if (f->var_count == 6) {
        /* 3-row x 2-column grid for Combined Gas Law:
           Left col: 0=P1, 1=V1, 2=T1 | Right col: 3=P2, 4=V2, 5=T2 */
        for (int i = 0; i < 6; i++) {
            const var_spec_t *vs = &f->vars[i];
            int col = i / 3;
            int row = i % 3;
            int x0 = (col == 0) ? 6 : 200;
            int x1 = (col == 0) ? 194 : (SCREEN_W - 7);
            int y = 50 + row * 26;
            int active = (i == s->focus);
            int is_empty = (s->inputs[i][0] == '\0');
            int is_solved = (s->state == RES_OK && s->solved_var == i);

            uint16_t box_fill = active ? COL_INPUT_ACT : COL_INPUT_BG;
            uint16_t box_bdr = is_solved ? COL_SEL_BORDER : (active ? COL_INPUT_FOCUS : COL_INPUT_BORDER);
            r_draw_box(x0 + 36, y + 1, x1 - 48, y + 22, box_fill, box_bdr);

            r_draw_ascii(x0 + 2, y + 3, vs->unit, COL_TEXT_DIM);
            if (is_solved) {
                r_draw_ascii(x0 + 41, y + 3, s->res_val, COL_RES_TEXT);
            } else if (is_empty) {
                r_draw_ascii(x0 + 41, y + 3, "?", active ? COL_GOLD : COL_TEXT_DIM);
            } else {
                int cx = r_draw_ascii(x0 + 41, y + 3, s->inputs[i], COL_TEXT);
                if (active && cx < x1 - 52) {
                    drect(cx + 1, y + 4, cx + 2, y + 17, COL_CYAN);
                }
            }
            r_draw_ascii(x1 - 44, y + 3, vs->sym, active ? COL_GOLD : COL_CYAN);
            if (app_is_arabic()) {
                r_draw_text_box(x1 - 24, x1 - 2, y + 2,
                                (row == 0) ? "ض" : ((row == 1) ? "ح" : "ك"),
                                2, active ? COL_TEXT : COL_TEXT_DIM, 0, SCREEN_H, 2);
            } else {
                r_draw_ascii(x1 - 20, y + 3,
                             (row == 0) ? "P" : ((row == 1) ? "V" : "T"),
                             active ? COL_TEXT : COL_TEXT_DIM);
            }
        }
        const char *tnote = app_is_arabic() ? "T بالكلفن = C + 273" : "T in Kelvin = C + 273";
        r_draw_text_box(12, SCREEN_W - 12, 130, tnote, strlen(tnote),
                        COL_GOLD, 128, 150, dir);
    } else {
        int y = VAR_START_Y;
        for (int i = 0; i < f->var_count; i++) {
            const var_spec_t *vs = &f->vars[i];
            int active = (i == s->focus);
            int is_empty = (s->inputs[i][0] == '\0');
            int is_solved = (s->state == RES_OK && s->solved_var == i);

            if (active) {
                drect(4, y, SCREEN_W - 5, y + VAR_ROW_H - 3, COL_ROW_ACT);
            }

            /* Unit on left */
            r_draw_ascii(8, y + 3, vs->unit, COL_TEXT_DIM);

            /* Input box */
            uint16_t box_fill = active ? COL_INPUT_ACT : COL_INPUT_BG;
            uint16_t box_bdr = is_solved ? COL_SEL_BORDER : (active ? COL_INPUT_FOCUS : COL_INPUT_BORDER);
            r_draw_box(50, y + 1, 206, y + VAR_ROW_H - 4, box_fill, box_bdr);

            if (is_solved) {
                r_draw_ascii(56, y + 3, s->res_val, COL_RES_TEXT);
            } else if (is_empty) {
                if (f->id == FID_PENDULUM && i == 2) {
                    r_draw_ascii(56, y + 3, "9.8 (def)", COL_GOLD);
                } else {
                    r_draw_ascii(56, y + 3, "?", active ? COL_GOLD : COL_TEXT_DIM);
                }
            } else {
                int cx = r_draw_ascii(56, y + 3, s->inputs[i], COL_TEXT);
                if (active && cx < 200) {
                    drect(cx + 1, y + 4, cx + 2, y + 16, COL_CYAN);
                }
            }

            /* Symbol badge */
            r_draw_ascii(212, y + 3, vs->sym, active ? COL_GOLD : COL_CYAN);

            /* Variable label (EN or AR) */
            const char *vlbl = f_var(f, i);
            r_draw_text_box(246, SCREEN_W - 8, y + 2,
                            vlbl, strlen(vlbl),
                            active ? COL_TEXT : COL_TEXT_DIM, 0, SCREEN_H, dir);

            y += VAR_ROW_H;
        }
    }

    /* Result / status box */
    if (s->state == RES_OK) {
        const var_spec_t *sv = &f->vars[s->solved_var];
        r_draw_box(8, RES_TOP, SCREEN_W - 8, RES_BOTTOM, COL_RES_BG, COL_RES_BORDER);

        if (app_is_arabic()) {
            snprintf(g_top_ar, sizeof(g_top_ar), "النتيجة: %s", f_var(f, s->solved_var));
        } else {
            snprintf(g_top_ar, sizeof(g_top_ar), "Result: %s", f_var(f, s->solved_var));
        }
        r_draw_text_box(16, SCREEN_W - 16, RES_TOP + 5,
                        g_top_ar, strlen(g_top_ar), COL_RES_TEXT, RES_TOP, RES_BOTTOM, dir);

        set_cstr(g_ans_line, sizeof(g_ans_line), sv->sym);
        cat_cstr(g_ans_line, sizeof(g_ans_line), " = ");
        cat_cstr(g_ans_line, sizeof(g_ans_line), s->res_val);
        cat_cstr(g_ans_line, sizeof(g_ans_line), " ");
        cat_cstr(g_ans_line, sizeof(g_ans_line), sv->unit);
        int aw = r_measure_ascii(g_ans_line);
        int ax = (SCREEN_W - aw) / 2;
        if (ax < 14) ax = 14;
        r_draw_ascii(ax, RES_TOP + 27, g_ans_line, COL_TEXT);
    } else if (s->state == RES_ERR) {
        r_draw_box(8, RES_TOP, SCREEN_W - 8, RES_BOTTOM, COL_ERR_BG, COL_ERR_BORDER);
        r_draw_text_box(16, SCREEN_W - 16, RES_TOP + 16,
                        s->res_msg, strlen(s->res_msg),
                        COL_ERR_TEXT, RES_TOP, RES_BOTTOM, dir);
    } else {
        r_draw_box(8, RES_TOP, SCREEN_W - 8, RES_BOTTOM, COL_BG_BAR, COL_BORDER);
        const char *hint1 = app_is_arabic()
            ? "اترك متغيراً واحداً (?) كمجهول ثم اضغط F6 أو EXE"
            : "Leave 1 field (?) blank, then press F6 or EXE";
        const char *hint2 = "F5: Units   F3: E   F2: -   F1: Clr";
        r_draw_text_box(14, SCREEN_W - 14, RES_TOP + 7,
                        hint1, strlen(hint1), COL_TEXT_DIM, RES_TOP, RES_BOTTOM, dir);
        int hw = r_measure_ascii(hint2);
        r_draw_ascii((SCREEN_W - hw) / 2, RES_TOP + 28, hint2, COL_CYAN);
    }

    r_draw_fkeybar("Clr", "(-)", "E", "Menu", "Units", "SOLVE");
    dupdate();
}

static void solver_run(const formula_t *f, int menu_pos)
{
    memset(&g_solver, 0, sizeof(g_solver));
    g_solver.solved_var = -1;

    for (;;) {
        solver_draw(&g_solver, f, menu_pos);

        key_event_t ev;
        int grc = app_getkey(&ev);
        if (grc < 0) return;
        if (grc == 0) continue;

        char *cur = g_solver.inputs[g_solver.focus];
        size_t len = strlen(cur);

        switch (ev.key) {
        case KEY_EXIT:
        case KEY_F4:
            return;

        case KEY_F5:
            if (unit_popup_run(cur)) {
                g_solver.state = RES_NONE;
            }
            if (app_reset_requested()) return;
            break;

        case KEY_UP:
            g_solver.focus = (g_solver.focus + f->var_count - 1) % f->var_count;
            break;

        case KEY_DOWN:
            g_solver.focus = (g_solver.focus + 1) % f->var_count;
            break;

        case KEY_LEFT:
        case KEY_RIGHT:
            if (f->var_count == 6) {
                g_solver.focus = (g_solver.focus + 3) % 6;
            }
            break;

        case KEY_F1: /* Clear all */
            memset(g_solver.inputs, 0, sizeof(g_solver.inputs));
            g_solver.state = RES_NONE;
            g_solver.solved_var = -1;
            g_solver.focus = 0;
            break;

        case KEY_ACON: /* Clear current field */
            cur[0] = '\0';
            g_solver.state = RES_NONE;
            break;

        case KEY_DEL:
            if (len > 0) {
                cur[len - 1] = '\0';
                g_solver.state = RES_NONE;
            }
            break;

        case KEY_0: field_append_char(cur, '0'); g_solver.state = RES_NONE; break;
        case KEY_1: field_append_char(cur, '1'); g_solver.state = RES_NONE; break;
        case KEY_2: field_append_char(cur, '2'); g_solver.state = RES_NONE; break;
        case KEY_3: field_append_char(cur, '3'); g_solver.state = RES_NONE; break;
        case KEY_4: field_append_char(cur, '4'); g_solver.state = RES_NONE; break;
        case KEY_5: field_append_char(cur, '5'); g_solver.state = RES_NONE; break;
        case KEY_6: field_append_char(cur, '6'); g_solver.state = RES_NONE; break;
        case KEY_7: field_append_char(cur, '7'); g_solver.state = RES_NONE; break;
        case KEY_8: field_append_char(cur, '8'); g_solver.state = RES_NONE; break;
        case KEY_9: field_append_char(cur, '9'); g_solver.state = RES_NONE; break;
        case KEY_DOT: field_append_char(cur, '.'); g_solver.state = RES_NONE; break;

        case KEY_NEG:
        case KEY_SUB:
        case KEY_F2:
            field_toggle_sign(cur);
            g_solver.state = RES_NONE;
            break;

        case KEY_EXP:
        case KEY_F3:
            field_append_char(cur, 'E');
            g_solver.state = RES_NONE;
            break;

        case KEY_F6:
            solver_compute(&g_solver, f);
            break;

        case KEY_EXE: {
            int last_empty = -1;
            int empty = count_empty_fields(&g_solver, f->var_count, &last_empty);
            if (empty == 1 || (f->id == FID_PENDULUM && empty == 2 && g_solver.inputs[2][0] == '\0')) {
                solver_compute(&g_solver, f);
            } else if (empty > 1) {
                g_solver.focus = (g_solver.focus + 1) % f->var_count;
            } else {
                solver_compute(&g_solver, f);
            }
            break;
        }

        default:
            break;
        }
    }
}

static void menu_draw(int sel, int top)
{
    r_clear();

    int dir = app_is_arabic() ? 2 : 1;
    snprintf(g_hdr_num, sizeof(g_hdr_num), "%d/%d", sel + 1, FORMULA_COUNT);
    r_draw_header(app_is_arabic() ? "قوانين فيزياء 3-1" : "Physics 3-1 Formulas", g_hdr_num);

    for (int r = 0; r < MENU_ROWS_VIS; r++) {
        int idx = top + r;
        if (idx >= FORMULA_COUNT) break;
        const formula_t *f = &FORMULAS[MENU_ORDER[idx]];
        int y = MENU_TOP + r * MENU_ROW_H;
        int is_sel = (idx == sel);

        if (is_sel) {
            drect(0, y, SCREEN_W - 8, y + MENU_ROW_H - 1, COL_SEL_GREEN);
            drect(SCREEN_W - 10, y + 1, SCREEN_W - 8, y + MENU_ROW_H - 2, COL_SEL_BORDER);
        }

        /* Compact LTR equation preview on the left */
        r_draw_ascii(6, y + 1, f->short_eq, is_sel ? COL_RES_TEXT : COL_TEXT_DIM);

        /* Formula chapter & name (EN or AR) */
        snprintf(g_label, sizeof(g_label), "[%s] %s", f_chap(f), f_name(f));
        int eq_w = r_measure_ascii(f->short_eq);
        r_draw_text_box(12 + eq_w, SCREEN_W - 14, y + 1,
                        g_label, strlen(g_label),
                        is_sel ? COL_RES_TEXT : COL_TEXT, MENU_TOP, MENU_BOTTOM, dir);
    }

    int max_top = FORMULA_COUNT - MENU_ROWS_VIS;
    if (max_top > 0) {
        r_draw_scrollbar(top, max_top, MENU_TOP, MENU_H);
    }

    r_draw_fkeybar("PgUp", "Cards", "PgDn", "", "Units", "Open");
    dupdate();
}

int main(void)
{
    for (;;) {
        if (!calc_launcher_run()) return 0;
        app_clear_reset();

        int sel = 0;
        int top = 0;
        int max_top = FORMULA_COUNT - MENU_ROWS_VIS;
        if (max_top < 0) max_top = 0;

        for (;;) {
            if (sel < top) top = sel;
            if (sel >= top + MENU_ROWS_VIS) top = sel - MENU_ROWS_VIS + 1;
            if (top < 0) top = 0;
            if (top > max_top) top = max_top;

            menu_draw(sel, top);

            key_event_t ev;
            int grc = app_getkey(&ev);
            if (grc < 0) break;
            if (grc == 0) continue;

            if (ev.key == KEY_EXIT) {
                break;
            } else if (ev.key == KEY_UP) {
                if (sel > 0) sel--;
            } else if (ev.key == KEY_DOWN) {
                if (sel < FORMULA_COUNT - 1) sel++;
            } else if (ev.key == KEY_F1) {
                sel -= MENU_ROWS_VIS;
                if (sel < 0) sel = 0;
            } else if (ev.key == KEY_F2) {
                phys_cards_run();
                if (app_reset_requested()) break;
            } else if (ev.key == KEY_F3) {
                sel += MENU_ROWS_VIS;
                if (sel >= FORMULA_COUNT) sel = FORMULA_COUNT - 1;
            } else if (ev.key == KEY_F5) {
                unit_standalone_run();
                if (app_reset_requested()) break;
            } else if (ev.key == KEY_EXE || ev.key == KEY_F6) {
                solver_run(&FORMULAS[MENU_ORDER[sel]], sel);
                if (app_reset_requested()) break;
            }
        }
    }
}
