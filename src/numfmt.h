#ifndef PHYSOLV_NUMFMT_H
#define PHYSOLV_NUMFMT_H

#include <stddef.h>

/*
 * Parse a decimal or scientific-notation number string into a 64-bit double.
 * Accepts optional leading +/-, integer/decimal digits, and optional E/e exponent
 * (e.g. "4E-6", "3E8", "1.6E-19", "-12", ".5").
 * Returns 1 on success, 0 if empty, malformed, or overflowing.
 */
int parse_double(const char *s, double *out);

/*
 * Format a 64-bit double safely on 32-bit big-endian SH-4A without snprintf
 * or 64-bit integer varargs.
 * - Uses clean uppercase scientific notation (e.g. "4E9", "1.5E8", "3.2E-19")
 *   when |val| >= 1e6 or (0 < |val| < 1e-3).
 * - Uses clean fixed decimals with trailing zeros trimmed otherwise
 *   (e.g. "0.8", "0.25", "30", "-12").
 */
void format_double(double val, char *out, size_t out_sz);

#endif /* PHYSOLV_NUMFMT_H */
