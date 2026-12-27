#include "config.h"
#include "formulas.h"
#include "numfmt.h"
#include "render.h"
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

    if (empty == 0) {
        s->state = RES_ERR;
        snprintf(s->res_msg, sizeof(s->res_msg), "اترك متغيراً واحداً فارغاً (?) للحساب");
        return;
    }
    if (empty > 1) {
        s->state = RES_ERR;
        snprintf(s->res_msg, sizeof(s->res_msg), "أدخل %d قيم واترك مجهولاً واحداً فقط", f->var_count - 1);
        return;
    }

    double vals[MAX_VARS];
    for (int i = 0; i < f->var_count; i++) {
        vals[i] = 0.0;
        if (i == unknown) continue;
        if (!parse_double(s->inputs[i], &vals[i])) {
            s->state = RES_ERR;
            s->focus = i;
            snprintf(s->res_msg, sizeof(s->res_msg), "قيمة غير صالحة للمتغير %s", f->vars[i].sym);
            return;
        }
    }

    double ans = 0.0;
    int rc = formula_solve(f->id, vals, unknown, &ans);
    if (rc == SOLVE_ERR_DIV0) {
        s->state = RES_ERR;
        snprintf(s->res_msg, sizeof(s->res_msg), "خطأ: قسمة على صفر!");
        return;
    }
    if (rc == SOLVE_ERR_DOM) {
        s->state = RES_ERR;
        snprintf(s->res_msg, sizeof(s->res_msg), "خطأ: قيمة خارج النطاق (جذر سالب)!");
        return;
    }
    if (rc != SOLVE_OK) {
        s->state = RES_ERR;
        snprintf(s->res_msg, sizeof(s->res_msg), "خطأ حسابي (غير معرّف)!");
        return;
    }

    format_double(ans, s->res_val, sizeof(s->res_val));
    s->solved_var = unknown;
    s->state = RES_OK;
}

static void solver_draw(const solver_t *s, const formula_t *f)
{
    r_clear();

    char hdr_ar[96];
    char hdr_num[16];
    snprintf(hdr_ar, sizeof(hdr_ar), "[%s] %s", f->chapter_ar, f->name_ar);
    snprintf(hdr_num, sizeof(hdr_num), "#%d/%d", f->id + 1, FORMULA_COUNT);
    r_draw_header(hdr_ar, hdr_num);

    /* Blue/cyan LTR formula display box */
    r_draw_box(8, EQ_TOP, SCREEN_W - 8, EQ_BOTTOM, COL_EQ_BG, COL_EQ_BORDER);
    int eq_w = r_measure_ascii(f->eq_ltr);
    int eq_x = (SCREEN_W - eq_w) / 2;
    if (eq_x < 12) eq_x = 12;
    r_draw_ascii(eq_x, EQ_TOP + 3, f->eq_ltr, COL_EQ_TEXT);

    /* Variable input rows */
    int y = VAR_START_Y;
    for (int i = 0; i < f->var_count; i++) {
        const var_spec_t *vs = &f->vars[i];
        int active = (i == s->focus);
        int is_empty = (s->inputs[i][0] == '\0');
        int is_solved = (s->state == RES_OK && s->solved_var == i);

        /* Subtle active row accent */
        if (active) {
            drect(4, y, SCREEN_W - 5, y + VAR_ROW_H - 3, C_RGB(4, 7, 13));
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
            r_draw_ascii(56, y + 3, "?", active ? COL_GOLD : COL_TEXT_DIM);
        } else {
            int cx = r_draw_ascii(56, y + 3, s->inputs[i], COL_TEXT);
            if (active && cx < 200) {
                drect(cx + 1, y + 4, cx + 2, y + 16, COL_CYAN);
            }
        }

        /* Symbol badge */
        r_draw_ascii(212, y + 3, vs->sym, active ? COL_GOLD : COL_CYAN);

        /* Arabic variable label (right-aligned) */
        r_draw_text_box(246, SCREEN_W - 8, y + 2,
                        vs->ar_label, strlen(vs->ar_label),
                        active ? COL_TEXT : COL_TEXT_DIM, 0, SCREEN_H, 2);

        y += VAR_ROW_H;
    }

    /* Result / status box */
    if (s->state == RES_OK) {
        const var_spec_t *sv = &f->vars[s->solved_var];
        r_draw_box(8, RES_TOP, SCREEN_W - 8, RES_BOTTOM, COL_RES_BG, COL_RES_BORDER);

        char top_ar[80];
        snprintf(top_ar, sizeof(top_ar), "النتيجة: %s", sv->ar_label);
        r_draw_text_box(16, SCREEN_W - 16, RES_TOP + 5,
                        top_ar, strlen(top_ar), COL_RES_TEXT, RES_TOP, RES_BOTTOM, 2);

        char ans_line[64];
        snprintf(ans_line, sizeof(ans_line), "%s = %s %s", sv->sym, s->res_val, sv->unit);
        int aw = r_measure_ascii(ans_line);
        int ax = (SCREEN_W - aw) / 2;
        if (ax < 14) ax = 14;
        r_draw_ascii(ax, RES_TOP + 27, ans_line, COL_TEXT);
    } else if (s->state == RES_ERR) {
        r_draw_box(8, RES_TOP, SCREEN_W - 8, RES_BOTTOM, COL_ERR_BG, COL_ERR_BORDER);
        r_draw_text_box(16, SCREEN_W - 16, RES_TOP + 16,
                        s->res_msg, strlen(s->res_msg),
                        COL_ERR_TEXT, RES_TOP, RES_BOTTOM, 2);
    } else {
        r_draw_box(8, RES_TOP, SCREEN_W - 8, RES_BOTTOM, COL_BG_BAR, COL_BORDER);
        const char *hint1 = "اترك متغيراً واحداً (?) كمجهول ثم اضغط F6 أو EXE";
        const char *hint2 = "EXP/F3: E   (-)/F2: -   F1: Clear All";
        r_draw_text_box(14, SCREEN_W - 14, RES_TOP + 7,
                        hint1, strlen(hint1), COL_TEXT_DIM, RES_TOP, RES_BOTTOM, 2);
        int hw = r_measure_ascii(hint2);
        r_draw_ascii((SCREEN_W - hw) / 2, RES_TOP + 28, hint2, COL_CYAN);
    }

    r_draw_fkeybar("Clr", "(-)", "E", "", "Menu", "SOLVE");
    dupdate();
}

static void solver_run(const formula_t *f)
{
    solver_t s;
    memset(&s, 0, sizeof(s));
    s.solved_var = -1;

    for (;;) {
        solver_draw(&s, f);

        key_event_t ev = getkey_opt(GETKEY_DEFAULT | GETKEY_REP_ARROWS, NULL);
        if (ev.type != KEYEV_DOWN && ev.type != KEYEV_HOLD) continue;

        char *cur = s.inputs[s.focus];
        size_t len = strlen(cur);

        switch (ev.key) {
        case KEY_EXIT:
        case KEY_F5:
            return;

        case KEY_UP:
            s.focus = (s.focus + f->var_count - 1) % f->var_count;
            break;

        case KEY_DOWN:
            s.focus = (s.focus + 1) % f->var_count;
            break;

        case KEY_F1: /* Clear all */
            memset(s.inputs, 0, sizeof(s.inputs));
            s.state = RES_NONE;
            s.solved_var = -1;
            s.focus = 0;
            break;

        case KEY_ACON: /* Clear current field */
            cur[0] = '\0';
            s.state = RES_NONE;
            break;

        case KEY_DEL:
            if (len > 0) {
                cur[len - 1] = '\0';
                s.state = RES_NONE;
            }
            break;

        case KEY_0: field_append_char(cur, '0'); s.state = RES_NONE; break;
        case KEY_1: field_append_char(cur, '1'); s.state = RES_NONE; break;
        case KEY_2: field_append_char(cur, '2'); s.state = RES_NONE; break;
        case KEY_3: field_append_char(cur, '3'); s.state = RES_NONE; break;
        case KEY_4: field_append_char(cur, '4'); s.state = RES_NONE; break;
        case KEY_5: field_append_char(cur, '5'); s.state = RES_NONE; break;
        case KEY_6: field_append_char(cur, '6'); s.state = RES_NONE; break;
        case KEY_7: field_append_char(cur, '7'); s.state = RES_NONE; break;
        case KEY_8: field_append_char(cur, '8'); s.state = RES_NONE; break;
        case KEY_9: field_append_char(cur, '9'); s.state = RES_NONE; break;
        case KEY_DOT: field_append_char(cur, '.'); s.state = RES_NONE; break;

        case KEY_NEG:
        case KEY_SUB:
        case KEY_F2:
            field_toggle_sign(cur);
            s.state = RES_NONE;
            break;

        case KEY_EXP:
        case KEY_F3:
            field_append_char(cur, 'E');
            s.state = RES_NONE;
            break;

        case KEY_F6:
            solver_compute(&s, f);
            break;

        case KEY_EXE: {
            int last_empty = -1;
            int empty = count_empty_fields(&s, f->var_count, &last_empty);
            if (empty == 1) {
                solver_compute(&s, f);
            } else if (empty > 1) {
                s.focus = (s.focus + 1) % f->var_count;
            } else {
                solver_compute(&s, f);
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

    char cnt[20];
    snprintf(cnt, sizeof(cnt), "%d/%d", sel + 1, FORMULA_COUNT);
    r_draw_header("قوانين فيزياء 3-1", cnt);

    for (int r = 0; r < MENU_ROWS_VIS; r++) {
        int idx = top + r;
        if (idx >= FORMULA_COUNT) break;
        const formula_t *f = &FORMULAS[idx];
        int y = MENU_TOP + r * MENU_ROW_H;
        int is_sel = (idx == sel);

        if (is_sel) {
            drect(0, y, SCREEN_W - 8, y + MENU_ROW_H - 1, COL_SEL_GREEN);
            drect(SCREEN_W - 10, y + 1, SCREEN_W - 8, y + MENU_ROW_H - 2, COL_SEL_BORDER);
        }

        /* Compact LTR equation preview on the left */
        r_draw_ascii(6, y + 1, f->short_eq, is_sel ? COL_RES_TEXT : COL_TEXT_DIM);

        /* Right-aligned Arabic "[فX] name" */
        char label[96];
        snprintf(label, sizeof(label), "[%s] %s", f->chapter_ar, f->name_ar);
        int eq_w = r_measure_ascii(f->short_eq);
        r_draw_text_box(12 + eq_w, SCREEN_W - 14, y + 1,
                        label, strlen(label),
                        is_sel ? COL_RES_TEXT : COL_TEXT, MENU_TOP, MENU_BOTTOM, 2);
    }

    int max_top = FORMULA_COUNT - MENU_ROWS_VIS;
    if (max_top > 0) {
        r_draw_scrollbar(top, max_top, MENU_TOP, MENU_H);
    }

    r_draw_fkeybar("PgUp", "PgDn", "", "", "", "Open");
    dupdate();
}

int main(void)
{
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

        key_event_t ev = getkey_opt(GETKEY_DEFAULT | GETKEY_REP_ARROWS, NULL);
        if (ev.type != KEYEV_DOWN && ev.type != KEYEV_HOLD) continue;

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
            sel += MENU_ROWS_VIS;
            if (sel >= FORMULA_COUNT) sel = FORMULA_COUNT - 1;
        } else if (ev.key == KEY_EXE || ev.key == KEY_F6) {
            solver_run(&FORMULAS[sel]);
        }
    }

    return 0;
}
