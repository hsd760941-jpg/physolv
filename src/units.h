#ifndef PHYSOLV_UNITS_H
#define PHYSOLV_UNITS_H

#include <stddef.h>

#define UNIT_CONV_COUNT 11

typedef struct {
    const char *label;
    const char *factor_txt;
    const char *from_u;
    const char *to_u;
    double mul;
    double add;
} unit_conv_t;

extern const unit_conv_t UNIT_CONVS[UNIT_CONV_COUNT];

/* Convert numeric value using conversion `conv_id` (0..UNIT_CONV_COUNT-1).
   Returns 1 on success, 0 on invalid id or non-finite input/output. */
int unit_convert(int conv_id, double in_val, double *out_val);

/* Parse `in_str`, convert with `conv_id`, and format into `out_str`
   using pure uint32_t SH-4A-safe format_double(). Returns 1 on success, 0 on error. */
int unit_convert_str(int conv_id, const char *in_str, char *out_str, size_t out_sz);

#endif /* PHYSOLV_UNITS_H */
