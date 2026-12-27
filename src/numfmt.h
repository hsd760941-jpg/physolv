#ifndef PHYSOLV_NUMFMT_H
#define PHYSOLV_NUMFMT_H

#include <stddef.h>

/*
 * Parse a decimal or scientific-notation number string into double.
 * Accepts optional leading +/-, digits, decimal point, and optional E/e exponent.
 * Returns 1 on success, 0 if empty or malformed.
 */
int parse_double(const char *s, double *out);

/*
 * Format double cleanly without relying on libc float snprintf.
 * Uses scientific notation (e.g. 1.6e-19, 9e+9) when |val| < 1e-3 or |val| >= 1e6,
 * otherwise clean fixed decimals with trailing zeros trimmed (up to 6 sig figs).
 */
void format_double(double val, char *out, size_t out_sz);

#endif /* PHYSOLV_NUMFMT_H */
