#include "numfmt.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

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
    while (*s >= '0' && *s <= '9') {
        val = val * 10.0 + (double)(*s - '0');
        digits++;
        s++;
    }

    if (*s == '.') {
        s++;
        double frac = 0.1;
        while (*s >= '0' && *s <= '9') {
            val += (double)(*s - '0') * frac;
            frac *= 0.1;
            digits++;
            s++;
        }
    }

    if (digits == 0) return 0;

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

        if (exp_val > 308) {
            if (exp_neg) {
                val = 0.0;
            } else {
                return 0; /* Overflow */
            }
        } else {
            double p10 = 1.0;
            double base = 10.0;
            int e = exp_val;
            while (e > 0) {
                if (e & 1) p10 *= base;
                e >>= 1;
                if (e > 0) base *= base;
            }
            if (exp_neg) val /= p10;
            else val *= p10;
        }
    }

    while (*s == ' ') s++;
    if (*s != '\0') return 0;

    if (neg) val = -val;
    if (!isfinite(val)) return 0;

    *out = val;
    return 1;
}

static void trim_zeros(char *num)
{
    char *dot = strchr(num, '.');
    if (!dot) return;
    char *end = num + strlen(num);
    while (end > dot + 1 && *(end - 1) == '0') end--;
    if (end == dot + 1) end = dot;
    *end = '\0';
}

void format_double(double val, char *out, size_t out_sz)
{
    if (!out || out_sz < 8) return;

    if (!isfinite(val)) {
        snprintf(out, out_sz, "ERR");
        return;
    }

    /* Snap sub-epsilon noise to exact 0 */
    if (val == 0.0 || fabs(val) < 1e-300) {
        snprintf(out, out_sz, "0");
        return;
    }

    int neg = 0;
    if (val < 0.0) {
        neg = 1;
        val = -val;
    }

    int use_sci = (val < 1e-3 || val >= 1e6);

    if (use_sci) {
        int exp10 = 0;
        while (val >= 10.0 && exp10 < 310) {
            val *= 0.1;
            exp10++;
        }
        while (val < 1.0 && exp10 > -310) {
            val *= 10.0;
            exp10--;
        }

        /* Round to 5 decimal places (6 significant digits total) */
        long scaled = (long)floor(val * 100000.0 + 0.5);
        if (scaled >= 1000000L) {
            scaled /= 10;
            exp10++;
        }
        long ipart = scaled / 100000L;
        long fpart = scaled % 100000L;

        char mant[24];
        snprintf(mant, sizeof(mant), "%ld.%05ld", ipart, fpart);
        trim_zeros(mant);

        snprintf(out, out_sz, "%s%se%s%d",
                 neg ? "-" : "",
                 mant,
                 (exp10 >= 0) ? "+" : "",
                 exp10);
    } else {
        /* Fixed decimal: choose decimals for 6 significant figures */
        int decimals = 5;
        if (val >= 100000.0) decimals = 0;
        else if (val >= 10000.0) decimals = 1;
        else if (val >= 1000.0) decimals = 2;
        else if (val >= 100.0) decimals = 3;
        else if (val >= 10.0) decimals = 4;
        else decimals = 5;

        double mult = 1.0;
        for (int i = 0; i < decimals; i++) mult *= 10.0;

        unsigned long long scaled = (unsigned long long)floor(val * mult + 0.5);
        unsigned long long div = (unsigned long long)mult;
        unsigned long long ipart = scaled / div;
        unsigned long long fpart = scaled % div;

        if (decimals == 0) {
            snprintf(out, out_sz, "%s%llu", neg ? "-" : "", ipart);
        } else {
            char tmp[32];
            snprintf(tmp, sizeof(tmp), "%llu.%0*llu", ipart, decimals, fpart);
            trim_zeros(tmp);
            snprintf(out, out_sz, "%s%s", neg ? "-" : "", tmp);
        }
    }

    if (strcmp(out, "-0") == 0) {
        snprintf(out, out_sz, "0");
    }
}
