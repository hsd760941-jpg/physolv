#include "units.h"
#include "numfmt.h"
#include <math.h>

const unit_conv_t UNIT_CONVS[UNIT_CONV_COUNT] = {
    { "1) cm -> m",    "x 1e-2",   "cm",  "m",    1e-2,  0.0    },
    { "2) mm -> m",    "x 1e-3",   "mm",  "m",    1e-3,  0.0    },
    { "3) nm -> m",    "x 1e-9",   "nm",  "m",    1e-9,  0.0    },
    { "4) uC -> C",    "x 1e-6",   "uC",  "C",    1e-6,  0.0    },
    { "5) nC -> C",    "x 1e-9",   "nC",  "C",    1e-9,  0.0    },
    { "6) km/kHz/kV",  "x 1e3",    "k-",  "base", 1e3,   0.0    },
    { "7) MHz -> Hz",  "x 1e6",    "MHz", "Hz",   1e6,   0.0    },
    { "8) mL -> L",    "x 1e-3",   "mL",  "L",    1e-3,  0.0    },
    { "9) C -> K",     "+ 273.15", "C",    "K",    1.0,   273.15 },
    { "10) uF -> F",   "x 1e-6",   "uF",   "F",    1e-6,  0.0    },
    { "11) cm^2->m^2", "x 1e-4",   "cm^2", "m^2",  1e-4,  0.0    },
};

int unit_convert(int conv_id, double in_val, double *out_val)
{
    if (!out_val || conv_id < 0 || conv_id >= UNIT_CONV_COUNT) return 0;
    if (!isfinite(in_val)) return 0;

    double res = in_val * UNIT_CONVS[conv_id].mul + UNIT_CONVS[conv_id].add;
    if (!isfinite(res)) return 0;

    *out_val = res;
    return 1;
}

int unit_convert_str(int conv_id, const char *in_str, char *out_str, size_t out_sz)
{
    if (!in_str || !out_str || out_sz < 8) return 0;

    double v = 0.0;
    if (!parse_double(in_str, &v)) return 0;

    double res = 0.0;
    if (!unit_convert(conv_id, v, &res)) return 0;

    format_double(res, out_str, out_sz);
    return 1;
}
