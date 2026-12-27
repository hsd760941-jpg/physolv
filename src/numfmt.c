#include "numfmt.h"
#include <math.h>
#include <stdint.h>
#include <string.h>

_Static_assert(sizeof(double) == 8, "64-bit IEEE-754 double required");

static double pow10_pos(int exp10)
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

int parse_double(const char *s, double *out)
{
    if (!s || !out) return 0;

    while (*s == ' ') s++;
    if (*s == '\0') return 0;

    int neg = 0;
    if (*s == '-') {
        neg = 1;
        s++;
    } else if (*s == '+') {
        s++;
    }

    double val = 0.0;
    int digits = 0;
    int frac_digits = 0;

    while (*s >= '0' && *s <= '9') {
        val = val * 10.0 + (double)(*s - '0');
        digits++;
        s++;
    }

    if (*s == '.') {
        s++;
        while (*s >= '0' && *s <= '9') {
            val = val * 10.0 + (double)(*s - '0');
            digits++;
            frac_digits++;
            s++;
        }
    }

    if (digits == 0) return 0;

    int exp_signed = 0;
    if (*s == 'E' || *s == 'e') {
        s++;
        int exp_neg = 0;
        if (*s == '-') {
            exp_neg = 1;
            s++;
        } else if (*s == '+') {
            s++;
        }
        int exp_digits = 0;
        int exp_val = 0;
        while (*s >= '0' && *s <= '9') {
            if (exp_val < 400) {
                exp_val = exp_val * 10 + (*s - '0');
            }
            exp_digits++;
            s++;
        }
        if (exp_digits == 0) return 0;
        exp_signed = exp_neg ? -exp_val : exp_val;
    }

    while (*s == ' ') s++;
    if (*s != '\0') return 0;

    if (val != 0.0) {
        int total_exp = exp_signed - frac_digits;
        if (total_exp > 308) {
            return 0; /* Overflow */
        } else if (total_exp < -340) {
            val = 0.0; /* Underflow to 0 */
        } else if (total_exp > 0) {
            val *= pow10_pos(total_exp);
        } else if (total_exp < 0) {
            int e = -total_exp;
            if (e > 308) {
                val /= pow10_pos(308);
                val /= pow10_pos(e - 308);
            } else {
                val /= pow10_pos(e);
            }
        }
    }

    if (neg) val = -val;
    if (!isfinite(val)) return 0;

    *out = val;
    return 1;
}

/* Append unsigned 32-bit integer as decimal digits into out[pos..out_sz-1]. */
static size_t append_u32(char *out, size_t out_sz, size_t pos, uint32_t v)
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
    while (n > 0 && pos + 1 < out_sz) {
        out[pos++] = rev[--n];
    }
    return pos;
}

/* Append zero-padded fractional digits with trailing zeros trimmed. */
static size_t append_frac_trimmed(char *out, size_t out_sz, size_t pos,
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
    while (len > 0 && fbuf[len - 1] == '0') {
        len--;
    }
    if (len == 0) return pos;

    if (pos + 1 < out_sz) out[pos++] = '.';
    for (int i = 0; i < len && pos + 1 < out_sz; i++) {
        out[pos++] = fbuf[i];
    }
    return pos;
}

static size_t copy_lit(char *out, size_t out_sz, const char *lit)
{
    size_t i = 0;
    while (lit[i] != '\0' && i + 1 < out_sz) {
        out[i] = lit[i];
        i++;
    }
    out[i] = '\0';
    return i;
}

void format_double(double val, char *out, size_t out_sz)
{
    if (!out || out_sz < 8) return;

    if (!isfinite(val)) {
        copy_lit(out, out_sz, "ERR");
        return;
    }

    if (val == 0.0 || fabs(val) < 1e-300) {
        copy_lit(out, out_sz, "0");
        return;
    }

    int neg = 0;
    if (val < 0.0) {
        neg = 1;
        val = -val;
    }

    size_t pos = 0;

    if (val >= 1e6 || val < 1e-3) {
        /* Normalize into [1.0, 10.0) using exact powers of 10 only */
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

        /* Safe 20-bit mantissa scaling (max 1,000,000) */
        uint32_t scaled = (uint32_t)(val * 100000.0 + 0.5);
        if (scaled >= 1000000U) {
            scaled = 100000U;
            exp10++;
        }
        uint32_t ipart = scaled / 100000U; /* 1..9 */
        uint32_t fpart = scaled % 100000U; /* 0..99999 */

        if (neg && pos + 1 < out_sz) out[pos++] = '-';
        pos = append_u32(out, out_sz, pos, ipart);
        pos = append_frac_trimmed(out, out_sz, pos, fpart, 5);

        if (pos + 1 < out_sz) out[pos++] = 'E';
        if (exp10 < 0) {
            if (pos + 1 < out_sz) out[pos++] = '-';
            pos = append_u32(out, out_sz, pos, (uint32_t)(-exp10));
        } else {
            pos = append_u32(out, out_sz, pos, (uint32_t)exp10);
        }
        out[pos] = '\0';
        return;
    }

    /* Fixed-point range: 1e-3 <= val < 1e6 */
    uint32_t ipart = (uint32_t)val; /* Guaranteed 0..999999 */
    double rem = val - (double)ipart;
    if (rem < 0.0) rem = 0.0;

    int decimals = 6;
    uint32_t scale = 1000000U;
    if (ipart >= 100000U)      { decimals = 0; scale = 1U;       }
    else if (ipart >= 10000U)  { decimals = 1; scale = 10U;      }
    else if (ipart >= 1000U)   { decimals = 2; scale = 100U;     }
    else if (ipart >= 100U)    { decimals = 3; scale = 1000U;    }
    else if (ipart >= 10U)     { decimals = 4; scale = 10000U;   }
    else if (ipart >= 1U)      { decimals = 5; scale = 100000U;  }
    else                       { decimals = 6; scale = 1000000U; }

    uint32_t fpart = (uint32_t)(rem * (double)scale + 0.5); /* Max 1,000,000 */
    if (fpart >= scale) {
        fpart = 0;
        ipart++;
        if (ipart >= 1000000U) {
            copy_lit(out, out_sz, neg ? "-1E6" : "1E6");
            return;
        }
    }

    if (ipart == 0 && fpart == 0) {
        copy_lit(out, out_sz, "0");
        return;
    }

    if (neg && pos + 1 < out_sz) out[pos++] = '-';
    pos = append_u32(out, out_sz, pos, ipart);
    pos = append_frac_trimmed(out, out_sz, pos, fpart, decimals);
    out[pos] = '\0';
}
