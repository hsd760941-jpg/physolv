/* Standalone unit tests for PHYSOLV analytical solver & number parser/formatter.
 * Compile & run:
 *   gcc -std=c11 -Wall -Wextra -Werror -Isrc tests/test_solver.c src/formulas.c src/numfmt.c -lm -o test_solver && ./test_solver
 */
#include "formulas.h"
#include "numfmt.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;

static void check_near(const char *label, double got, double expected, double rel_tol)
{
    double diff = fabs(got - expected);
    double scale = fabs(expected) > 1.0 ? fabs(expected) : 1.0;
    if (!isfinite(got) || diff > rel_tol * scale) {
        printf("FAIL [%s]: got %.12g, expected %.12g (diff=%.3g)\n", label, got, expected, diff);
        failures++;
    }
}

static void check_err(const char *label, int got, int expected)
{
    if (got != expected) {
        printf("FAIL [%s]: got err %d, expected %d\n", label, got, expected);
        failures++;
    }
}

static void check_parse(const char *s, int expect_ok, double expect_val)
{
    double v = 0.0;
    int ok = parse_double(s, &v);
    if (ok != expect_ok) {
        printf("FAIL [parse %s]: ok=%d, expected %d\n", s, ok, expect_ok);
        failures++;
        return;
    }
    if (ok) check_near(s, v, expect_val, 1e-12);
}

static void check_fmt(double val, const char *expect)
{
    char buf[32];
    format_double(val, buf, sizeof(buf));
    if (strcmp(buf, expect) != 0) {
        printf("FAIL [fmt %.12g]: got '%s', expected '%s'\n", val, buf, expect);
        failures++;
    }
}

int main(void)
{
    /* Reference consistent tuples for ALL 21 formulas */
    const double refs[FORMULA_COUNT][MAX_VARS] = {
        { 50.0, 200.0, 4.0, 0.0 },                                  /* 0: P=F/A */
        { 100.0, 6.0, 300.0, 2.0 },                                 /* 1: P1V1=P2V2 */
        { 10.0, 0.02, 500.0, 1.0 },                                 /* 2: F1/A1=F2/A2 */
        { 3.0, 15.0, 12.0, 0.0 },                                   /* 3: Fb=Wa-Ww */
        { 40.0, 200.0, 0.2, 0.0 },                                  /* 4: F=kx */
        { 0.005, 1.7, 340.0, 0.0 },                                 /* 5: T=L/v */
        { 170.0, 340.0, 1.0, 0.0 },                                 /* 6: d=vt/2 */
        { 340.0, 0.68, 500.0, 0.0 },                                /* 7: v=Lf */
        { 547.945205479452, 500.0, 340.0, 29.75 },                  /* 8: Doppler approach */
        { 1320.0, 3.0, 440.0, 0.0 },                                /* 9: fn=n*f1 */
        { 1750.0 / (4.0 * PHYS_PI * 4.0), 1750.0, 2.0, 0.0 },       /* 10: E=P/(4pir^2) */
        { 12.0, 24.0, 0.0, 0.0 },                                   /* 11: f=r/2 */
        { 10.0, 30.0, 15.0, 0.0 },                                  /* 12: 1/f=1/do+1/di */
        { -2.0, 4.0, 15.0, 30.0 },                                  /* 13: hi/ho=-di/do */
        { 1.5, 2.0e8, 0.0, 0.0 },                                   /* 14: n=3e8/v */
        { 6.0e-7, 3.0e-3, 4.0e-4, 2.0 },                            /* 15: Young Lmb=xd/L */
        { 4.8e-19, 3.0, 0.0, 0.0 },                                 /* 16: q=n*1.6e-19 */
        { 90.0, 1.0e-4, 1.0e-4, 1.0 },                              /* 17: Coulomb F=kq1q2/r^2 */
        { 250.0, 0.5, 2.0e-3, 0.0 },                                /* 18: E=F/q */
        { 24.0, 2.0, 12.0, 0.0 },                                   /* 19: W=q*V */
        { 5.0e-6, 6.0e-5, 12.0, 0.0 },                              /* 20: C=q/V */
    };

    /* 1. Round-trip every single variable of every single formula */
    int total_cases = 0;
    for (int fid = 0; fid < FORMULA_COUNT; fid++) {
        for (int u = 0; u < FORMULAS[fid].var_count; u++) {
            double out = 0.0;
            int rc = formula_solve(fid, refs[fid], u, &out);
            char lbl[64];
            snprintf(lbl, sizeof(lbl), "F%d_u%d", fid + 1, u);
            if (rc != SOLVE_OK) {
                printf("FAIL [%s]: unexpected err %d\n", lbl, rc);
                failures++;
            } else {
                check_near(lbl, out, refs[fid][u], 1e-9);
            }
            total_cases++;
        }
    }

    /* 2. Classic Physics 3-1 sheet examples */
    {
        /* Mirror: f=10 cm, do=30 cm -> di=15 cm */
        double v[MAX_VARS] = { 10.0, 30.0, 0.0, 0.0 }, ans = 0.0;
        check_err("mirror_di_rc", formula_solve(12, v, 2, &ans), SOLVE_OK);
        check_near("mirror_di", ans, 15.0, 1e-9);

        /* Coulomb: q1=2e-6 C, q2=-3e-6 C, r=0.3 m -> F=-0.6 N, and solve back for r */
        double c[MAX_VARS] = { 0.0, 2.0e-6, -3.0e-6, 0.3 };
        check_err("coulomb_F_rc", formula_solve(17, c, 0, &ans), SOLVE_OK);
        check_near("coulomb_F", ans, -0.6, 1e-9);
        c[0] = 0.6; /* Magnitude positive with opposite signs -> r still positive */
        check_err("coulomb_r_rc", formula_solve(17, c, 3, &ans), SOLVE_OK);
        check_near("coulomb_r", ans, 0.3, 1e-9);

        /* Young: x=5e-3 m, d=2e-4 m, L=2.0 m -> lambda=5e-7 m */
        double y[MAX_VARS] = { 0.0, 5.0e-3, 2.0e-4, 2.0 };
        check_err("young_lmb_rc", formula_solve(15, y, 0, &ans), SOLVE_OK);
        check_near("young_lmb", ans, 5.0e-7, 1e-9);

        /* Doppler: fs=440 Hz, v=343 m/s, vs=30 m/s -> fd=482.172524 Hz */
        double d[MAX_VARS] = { 0.0, 440.0, 343.0, 30.0 };
        check_err("doppler_fd_rc", formula_solve(8, d, 0, &ans), SOLVE_OK);
        check_near("doppler_fd", ans, 440.0 * 343.0 / 313.0, 1e-9);
    }

    /* 3. Error guards: division by zero & negative sqrt */
    {
        double z[MAX_VARS] = { 0.0, 10.0, 0.0, 0.0 }, ans = 0.0;
        check_err("div0_pressure", formula_solve(0, z, 0, &ans), SOLVE_ERR_DIV0);
        double d0[MAX_VARS] = { 0.0, 440.0, 340.0, 340.0 };
        check_err("div0_doppler", formula_solve(8, d0, 0, &ans), SOLVE_ERR_DIV0);
        double m0[MAX_VARS] = { 10.0, 10.0, 0.0, 0.0 };
        check_err("div0_mirror", formula_solve(12, m0, 2, &ans), SOLVE_ERR_DIV0);
        double neg_e[MAX_VARS] = { 10.0, -50.0, 0.0, 0.0 };
        check_err("dom_illum", formula_solve(10, neg_e, 2, &ans), SOLVE_ERR_DOM);
    }

    /* 4. Parser & formatter tests */
    check_parse("1.6E-19", 1, 1.6e-19);
    check_parse("3e8", 1, 3.0e8);
    check_parse("-0.05", 1, -0.05);
    check_parse(".5", 1, 0.5);
    check_parse("0", 1, 0.0);
    check_parse("", 0, 0.0);
    check_parse("-", 0, 0.0);
    check_parse(".", 0, 0.0);
    check_parse("1E", 0, 0.0);
    check_parse("1E-", 0, 0.0);
    check_parse("12abc", 0, 0.0);

    check_fmt(0.0, "0");
    check_fmt(15.0, "15");
    check_fmt(-10.0, "-10");
    check_fmt(9.81, "9.81");
    check_fmt(1.6e-19, "1.6e-19");
    check_fmt(3.0e8, "3e+8");
    check_fmt(9.0e9, "9e+9");
    check_fmt(482.172524, "482.173");
    check_fmt(5.0e-7, "5e-7");

    if (failures == 0) {
        printf("ALL TESTS PASSED (%d formula unknown solves + sheet examples + guards + parser/formatter)\n",
               total_cases);
        return 0;
    }
    printf("FAILED: %d errors\n", failures);
    return 1;
}
