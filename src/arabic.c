#include "arabic.h"
#include "font_ar.h"
#include "utf8.h"
#include "config.h"

typedef struct {
    uint16_t iso;
    uint16_t fin;
    uint16_t ini;
    uint16_t med;
} ar_form_t;

/* Joining table for U+0621 .. U+064A (42 entries) */
static const ar_form_t AR_FORMS[42] = {
    { 0xFE80, 0x0000, 0x0000, 0x0000 }, /* U+0621 HAMZA */
    { 0xFE81, 0xFE82, 0x0000, 0x0000 }, /* U+0622 ALEF MADDA */
    { 0xFE83, 0xFE84, 0x0000, 0x0000 }, /* U+0623 ALEF HAMZA ABOVE */
    { 0xFE85, 0xFE86, 0x0000, 0x0000 }, /* U+0624 WAW HAMZA */
    { 0xFE87, 0xFE88, 0x0000, 0x0000 }, /* U+0625 ALEF HAMZA BELOW */
    { 0xFE89, 0xFE8A, 0xFE8B, 0xFE8C }, /* U+0626 YEH HAMZA */
    { 0xFE8D, 0xFE8E, 0x0000, 0x0000 }, /* U+0627 ALEF */
    { 0xFE8F, 0xFE90, 0xFE91, 0xFE92 }, /* U+0628 BEH */
    { 0xFE93, 0xFE94, 0x0000, 0x0000 }, /* U+0629 TEH MARBUTA */
    { 0xFE95, 0xFE96, 0xFE97, 0xFE98 }, /* U+062A TEH */
    { 0xFE99, 0xFE9A, 0xFE9B, 0xFE9C }, /* U+062B THEH */
    { 0xFE9D, 0xFE9E, 0xFE9F, 0xFEA0 }, /* U+062C JEEM */
    { 0xFEA1, 0xFEA2, 0xFEA3, 0xFEA4 }, /* U+062D HAH */
    { 0xFEA5, 0xFEA6, 0xFEA7, 0xFEA8 }, /* U+062E KHAH */
    { 0xFEA9, 0xFEAA, 0x0000, 0x0000 }, /* U+062F DAL */
    { 0xFEAB, 0xFEAC, 0x0000, 0x0000 }, /* U+0630 THAL */
    { 0xFEAD, 0xFEAE, 0x0000, 0x0000 }, /* U+0631 REH */
    { 0xFEAF, 0xFEB0, 0x0000, 0x0000 }, /* U+0632 ZAIN */
    { 0xFEB1, 0xFEB2, 0xFEB3, 0xFEB4 }, /* U+0633 SEEN */
    { 0xFEB5, 0xFEB6, 0xFEB7, 0xFEB8 }, /* U+0634 SHEEN */
    { 0xFEB9, 0xFEBA, 0xFEBB, 0xFEBC }, /* U+0635 SAD */
    { 0xFEBD, 0xFEBE, 0xFEBF, 0xFEC0 }, /* U+0636 DAD */
    { 0xFEC1, 0xFEC2, 0xFEC3, 0xFEC4 }, /* U+0637 TAH */
    { 0xFEC5, 0xFEC6, 0xFEC7, 0xFEC8 }, /* U+0638 ZAH */
    { 0xFEC9, 0xFECA, 0xFECB, 0xFECC }, /* U+0639 AIN */
    { 0xFECD, 0xFECE, 0xFECF, 0xFED0 }, /* U+063A GHAIN */
    { 0x0000, 0x0000, 0x0000, 0x0000 }, /* U+063B */
    { 0x0000, 0x0000, 0x0000, 0x0000 }, /* U+063C */
    { 0x0000, 0x0000, 0x0000, 0x0000 }, /* U+063D */
    { 0x0000, 0x0000, 0x0000, 0x0000 }, /* U+063E */
    { 0x0000, 0x0000, 0x0000, 0x0000 }, /* U+063F */
    { 0x0640, 0x0640, 0x0640, 0x0640 }, /* U+0640 TATWEEL */
    { 0xFED1, 0xFED2, 0xFED3, 0xFED4 }, /* U+0641 FEH */
    { 0xFED5, 0xFED6, 0xFED7, 0xFED8 }, /* U+0642 QAF */
    { 0xFED9, 0xFEDA, 0xFEDB, 0xFEDC }, /* U+0643 KAF */
    { 0xFEDD, 0xFEDE, 0xFEDF, 0xFEE0 }, /* U+0644 LAM */
    { 0xFEE1, 0xFEE2, 0xFEE3, 0xFEE4 }, /* U+0645 MEEM */
    { 0xFEE5, 0xFEE6, 0xFEE7, 0xFEE8 }, /* U+0646 NOON */
    { 0xFEE9, 0xFEEA, 0xFEEB, 0xFEEC }, /* U+0647 HEH */
    { 0xFEED, 0xFEEE, 0x0000, 0x0000 }, /* U+0648 WAW */
    { 0xFEEF, 0xFEF0, 0x0000, 0x0000 }, /* U+0649 ALEF MAKSURA */
    { 0xFEF1, 0xFEF2, 0xFEF3, 0xFEF4 }, /* U+064A YEH */
};

static const ar_form_t *get_form(uint32_t cp)
{
    if (cp == 0x0671) cp = 0x0627; /* Alef Wasla -> Alef */
    if (cp >= 0x0621 && cp <= 0x064A) {
        const ar_form_t *f = &AR_FORMS[cp - 0x0621];
        if (f->iso != 0) return f;
    }
    return NULL;
}

static int joins_left(uint32_t cp)
{
    const ar_form_t *f = get_form(cp);
    return f && (f->ini != 0 || f->med != 0);
}

static int joins_right(uint32_t cp)
{
    const ar_form_t *f = get_form(cp);
    return f && (f->fin != 0 || f->med != 0);
}

static uint16_t lam_alef_ligature(uint32_t alef_cp, int joined_prev)
{
    if (alef_cp == 0x0671) alef_cp = 0x0627;
    switch (alef_cp) {
    case 0x0622: return joined_prev ? 0xFEF6 : 0xFEF5;
    case 0x0623: return joined_prev ? 0xFEF8 : 0xFEF7;
    case 0x0625: return joined_prev ? 0xFEFA : 0xFEF9;
    case 0x0627: return joined_prev ? 0xFEFC : 0xFEFB;
    default:     return 0;
    }
}

/* Distinct static BSS scratch buffers (no stack overflow, no caller/callee aliasing) */
static uint32_t g_shape_cps[MAX_LINE_GLYPHS];
static uint8_t  g_reorder_cls[MAX_LINE_GLYPHS];
static uint8_t  g_reorder_keep_brk[MAX_LINE_GLYPHS];
static uint16_t g_meas_glyphs[MAX_LINE_GLYPHS];

int ar_shape_line(const char *utf8, size_t len, uint16_t *out_glyphs, int max_glyphs)
{
    /* First decode non-diacritic codepoints into static BSS buffer */
    int n = 0;
    size_t i = 0;

    while (i < len && n < MAX_LINE_GLYPHS && n < max_glyphs) {
        uint32_t cp = 0;
        size_t adv = utf8_decode(utf8 + i, len - i, &cp);
        if (adv == 0) break;
        i += adv;

        /* Skip tashkeel & invisible marks without breaking adjacent letter joins */
        if (is_arabic_diacritic(cp)) continue;
        if (cp == '\r' || cp == '\n') continue;
        if (cp == '\t') cp = ' ';
        g_shape_cps[n++] = cp;
    }

    int out_n = 0;
    int prev_joins_left = 0;

    for (int k = 0; k < n && out_n < max_glyphs; k++) {
        uint32_t cur = g_shape_cps[k];

        /* Handle mandatory Lam-Alef ligatures */
        if (cur == 0x0644 && (k + 1) < n) {
            uint16_t lig = lam_alef_ligature(g_shape_cps[k + 1], prev_joins_left);
            if (lig != 0) {
                out_glyphs[out_n++] = lig;
                prev_joins_left = 0; /* Lam-Alef never joins to following letter */
                k++;                 /* Consume Alef */
                continue;
            }
        }

        const ar_form_t *f = get_form(cur);
        if (f) {
            int next_joins_right = (k + 1 < n) ? joins_right(g_shape_cps[k + 1]) : 0;
            int join_prev = prev_joins_left && (f->fin != 0 || f->med != 0);
            int join_next = next_joins_right && (f->ini != 0 || f->med != 0);

            uint16_t shaped;
            if (join_prev && join_next && f->med)
                shaped = f->med;
            else if (join_prev && f->fin)
                shaped = f->fin;
            else if (join_next && f->ini)
                shaped = f->ini;
            else
                shaped = f->iso;

            out_glyphs[out_n++] = shaped;
            prev_joins_left = joins_left(cur);
        } else {
            /* Pre-shaped PFB or ASCII or Arabic-Indic digit or punctuation */
            out_glyphs[out_n++] = (cur <= 0xFFFF) ? (uint16_t)cur : (uint16_t)'?';
            prev_joins_left = 0;
        }
    }

    return out_n;
}

static uint16_t mirror_bracket(uint16_t cp)
{
    switch (cp) {
    case '(':    return ')';
    case ')':    return '(';
    case '[':    return ']';
    case ']':    return '[';
    case '{':    return '}';
    case '}':    return '{';
    case '<':    return '>';
    case '>':    return '<';
    case 0x00AB: return 0x00BB; /* « -> » */
    case 0x00BB: return 0x00AB; /* » -> « */
    default:     return cp;
    }
}

enum {
    CLS_NEU = 0,
    CLS_LTR = 1,
    CLS_RTL = 2,
};

static int glyph_class(uint16_t cp)
{
    if (is_arabic_strong(cp)) return CLS_RTL;
    if (cp == 0x0640) return CLS_RTL; /* Tatweel */
    if (is_ltr_strong(cp) || is_digit_cp(cp)) return CLS_LTR;
    return CLS_NEU;
}

static int is_arabic_punct(uint16_t cp)
{
    return cp == 0x060C || cp == 0x061B || cp == 0x061F;
}

static void reverse_range(uint16_t *arr, int l, int r)
{
    while (l < r) {
        uint16_t tmp = arr[l];
        arr[l] = arr[r];
        arr[r] = tmp;
        l++;
        r--;
    }
}

int ar_has_rtl(const char *utf8, size_t len)
{
    size_t i = 0;
    while (i < len) {
        uint32_t cp = 0;
        size_t adv = utf8_decode(utf8 + i, len - i, &cp);
        if (adv == 0) break;
        i += adv;
        if (is_arabic_strong(cp)) return 1;
    }
    return 0;
}

int ar_reorder_visual(uint16_t *glyphs, int count, int force_ltr)
{
    if (count <= 0) return 0;
    if (force_ltr == 1) return 0;

    /* Determine base direction:
       mode == 1 -> force LTR
       mode == 2 -> force RTL (e.g. continuation of an RTL paragraph)
       mode == 0 -> auto-detect from line contents */
    int has_arabic = 0;
    int first_strong = CLS_NEU;
    for (int i = 0; i < count; i++) {
        int c = glyph_class(glyphs[i]);
        if (c == CLS_RTL) has_arabic = 1;
        if (first_strong == CLS_NEU && (c == CLS_RTL || c == CLS_LTR))
            first_strong = c;
    }

    int is_rtl = (force_ltr == 2) ? 1 : ((first_strong == CLS_RTL) || has_arabic);
    if (!is_rtl) return 0;

    /* Classify tokens in logical order */
    int lim = (count < MAX_LINE_GLYPHS) ? count : MAX_LINE_GLYPHS;
    for (int i = 0; i < lim; i++) {
        g_reorder_cls[i] = (uint8_t)glyph_class(glyphs[i]);
        g_reorder_keep_brk[i] = 0;
    }

    /* Treat paired brackets enclosing an LTR span (e.g. [CH1], (Newton), [EX1])
       as part of that LTR span instead of mirroring them in RTL context. */
    for (int i = 0; i < lim; i++) {
        uint16_t open = glyphs[i];
        uint16_t close = 0;
        if (open == '[') close = ']';
        else if (open == '(') close = ')';
        else if (open == '{') close = '}';
        if (!close) continue;

        int match = -1;
        int has_ltr = 0, has_rtl = 0;
        for (int j = i + 1; j < lim; j++) {
            if (glyphs[j] == close) { match = j; break; }
            if (glyphs[j] == open) break;
            if (g_reorder_cls[j] == CLS_LTR) has_ltr = 1;
            else if (g_reorder_cls[j] == CLS_RTL) has_rtl = 1;
        }
        if (match > i + 1 && has_ltr && !has_rtl) {
            for (int k = i; k <= match; k++) {
                g_reorder_cls[k] = CLS_LTR;
                g_reorder_keep_brk[k] = 1;
            }
        }
    }

    /* Mirror remaining brackets in RTL context (unless strictly inside an LTR span) */
    for (int i = 0; i < lim; i++) {
        if (g_reorder_keep_brk[i]) continue;
        uint16_t m = mirror_bracket(glyphs[i]);
        if (m != glyphs[i]) {
            int prev_ltr = (i > 0 && g_reorder_cls[i - 1] == CLS_LTR);
            int next_ltr = (i + 1 < lim && g_reorder_cls[i + 1] == CLS_LTR);
            if (!(prev_ltr && next_ltr))
                glyphs[i] = m;
        }
    }

    /* Promote neutral tokens strictly between two LTR tokens to LTR
       so math formulas (F = m * a, 9.81 m/s^2), dates (2026-12-27),
       and hyphenated words (fx-CG50, UTF-8) stay intact LTR. */
    for (int i = 0; i < lim; i++) {
        if (g_reorder_cls[i] != CLS_NEU || is_arabic_punct(glyphs[i])) continue;
        int l = i - 1;
        while (l >= 0 && g_reorder_cls[l] == CLS_NEU && !is_arabic_punct(glyphs[l])) l--;
        int r = i + 1;
        while (r < lim && g_reorder_cls[r] == CLS_NEU && !is_arabic_punct(glyphs[r])) r++;
        if (l >= 0 && r < lim && g_reorder_cls[l] == CLS_LTR && g_reorder_cls[r] == CLS_LTR) {
            /* Keep bracket pair untouched if mirroring was applied */
            if (glyphs[i] == '(' || glyphs[i] == ')' ||
                glyphs[i] == '[' || glyphs[i] == ']' ||
                glyphs[i] == '{' || glyphs[i] == '}' ||
                glyphs[i] == 0x00AB || glyphs[i] == 0x00BB) {
                /* Only promote parens inside math like (10)^2 */
                if ((glyphs[i] == '(' || glyphs[i] == ')') &&
                    ((i > 0 && g_reorder_cls[i - 1] == CLS_LTR) || (i + 1 < lim && g_reorder_cls[i + 1] == CLS_LTR))) {
                    g_reorder_cls[i] = CLS_LTR;
                }
            } else {
                g_reorder_cls[i] = CLS_LTR;
            }
        }
    }

    /* Also attach trailing math/tag chars like ^2 or % or ) after LTR if no Arabic follows */
    /* Reverse entire line into RTL visual order */
    reverse_range(glyphs, 0, lim - 1);
    for (int l = 0, r = lim - 1; l < r; l++, r--) {
        uint8_t t = g_reorder_cls[l];
        g_reorder_cls[l] = g_reorder_cls[r];
        g_reorder_cls[r] = t;
    }

    /* Reverse each maximal LTR run back to left-to-right */
    int i = 0;
    while (i < lim) {
        if (g_reorder_cls[i] == CLS_LTR) {
            int j = i;
            while (j < lim && g_reorder_cls[j] == CLS_LTR) j++;
            reverse_range(glyphs, i, j - 1);
            i = j;
        } else {
            i++;
        }
    }

    return 1;
}

int ar_measure_utf8(const char *utf8, size_t len)
{
    int n = ar_shape_line(utf8, len, g_meas_glyphs, MAX_LINE_GLYPHS);
    int w = 0;
    for (int i = 0; i < n; i++) {
        w += font_ar_get(g_meas_glyphs[i])->width;
    }
    return w;
}

size_t ar_find_wrap_len(const char *utf8, size_t len, int max_px)
{
    if (len == 0) return 0;
    if (max_px <= 0) {
        uint32_t cp;
        return utf8_decode(utf8, len, &cp);
    }

    /* Fast path: whole slice fits */
    if (ar_measure_utf8(utf8, len) <= max_px)
        return len;

    /* Binary/incremental search along UTF-8 boundaries, tracking last space */
    size_t pos = 0;
    size_t last_space_end = 0;
    size_t last_fit = 0;

    while (pos < len) {
        uint32_t cp = 0;
        size_t adv = utf8_decode(utf8 + pos, len - pos, &cp);
        if (adv == 0) break;
        size_t next = pos + adv;

        /* Skip measuring diacritic-only step separately (width unchanged) */
        if (!is_arabic_diacritic(cp)) {
            int w = ar_measure_utf8(utf8, next);
            if (w > max_px) {
                if (last_space_end > 0)
                    return last_space_end;
                if (last_fit > 0)
                    return last_fit;
                return next; /* Must consume at least 1 char */
            }
        }

        last_fit = next;
        if (cp == ' ' || cp == '\t')
            last_space_end = next;
        pos = next;
    }

    return len;
}
