#ifndef PHYSOLV_FORMULAS_H
#define PHYSOLV_FORMULAS_H

#ifndef MAX_VARS
#define MAX_VARS 6
#endif

#define FORMULA_COUNT 27

#define PHYS_PI        3.14159265358979323846
#define PHYS_C         3.0e8
#define PHYS_E         1.6e-19
#define PHYS_K         9.0e9
#define PHYS_R         8.314
#define PHYS_G_DEFAULT 9.8

#define FID_PENDULUM   25

#define SOLVE_OK         0
#define SOLVE_ERR_DIV0  -1
#define SOLVE_ERR_DOM   -2
#define SOLVE_ERR_NAN   -3
#define SOLVE_ERR_ID    -4
#define SOLVE_ERR_TIR   -5
#define SOLVE_ERR_MALUS -6

typedef struct {
    const char *ar_label;
    const char *sym;
    const char *unit;
} var_spec_t;

typedef struct {
    int id;                 /* 0..20 */
    const char *chapter_ar; /* e.g. "ف1" */
    const char *name_ar;    /* Arabic formula name */
    const char *eq_ltr;     /* Full LTR equation for solver box */
    const char *short_eq;   /* Compact LTR equation for menu row */
    int var_count;          /* 2..4 */
    var_spec_t vars[MAX_VARS];
} formula_t;

extern const formula_t FORMULAS[FORMULA_COUNT];

/*
 * Analytically solve formula `fid` (0..FORMULA_COUNT-1) for `unknown_idx`.
 * Known values must be populated in `vals[]` for all i != unknown_idx.
 * Returns SOLVE_OK (0) on success, or negative SOLVE_ERR_* code.
 */
int formula_solve(int fid, const double vals[MAX_VARS], int unknown_idx, double *out);

#endif /* PHYSOLV_FORMULAS_H */
