/* Standalone unit tests for PHYSOLV analytical solver & SH-4A-safe number formatter.
 * Compile & run:
 *   gcc -std=c11 -Wall -Wextra -Werror -Isrc tests/test_solver.c src/formulas.c src/numfmt.c -lm -o test_solver && ./test_solver
 */
#include "formulas.h"
#include "numfmt.h"
#include "units.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;
static char g_buf[32];
static char g_c1[32], g_c2[32], g_c3[32];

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

static void check_exam_str(const char *label, int fid, int u,
                           const char *s0, const char *s1, const char *s2, const char *s3,
                           const char *expect)
{
    const char *raw[MAX_VARS] = { s0, s1, s2, s3, NULL, NULL };
    double v[MAX_VARS] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
    for (int i = 0; i < FORMULAS[fid].var_count; i++) {
        if (i == u) continue;
        if (!parse_double(raw[i], &v[i])) {
            printf("FAIL [%s]: failed to parse input[%d]='%s'\n", label, i, raw[i]);
            failures++;
            return;
        }
    }
    double ans = 0.0;
    int rc = formula_solve(fid, v, u, &ans);
    if (rc != SOLVE_OK) {
        printf("FAIL [%s]: unexpected solve err %d\n", label, rc);
        failures++;
        return;
    }
    char buf[32];
    format_double(ans, buf, sizeof(buf));
    if (strcmp(buf, expect) != 0) {
        printf("FAIL [%s]: got '%s', expected '%s'\n", label, buf, expect);
        failures++;
    }
}

int main(void)
{
    /* Reference consistent tuples for ALL 27 formulas (static for <512 B stack) */
    static const double refs[FORMULA_COUNT][MAX_VARS] = {
        { 50.0, 200.0, 4.0, 0.0, 0.0, 0.0 },                            /* 0: P=F/A */
        { 100.0, 6.0, 300.0, 2.0, 0.0, 0.0 },                           /* 1: P1V1=P2V2 */
        { 10.0, 0.02, 500.0, 1.0, 0.0, 0.0 },                           /* 2: F1/A1=F2/A2 */
        { 3.0, 15.0, 12.0, 0.0, 0.0, 0.0 },                             /* 3: Fb=Fg-Fapp */
        { 40.0, 200.0, 0.2, 0.0, 0.0, 0.0 },                            /* 4: F=kx */
        { 0.005, 1.7, 340.0, 0.0, 0.0, 0.0 },                           /* 5: T=L/v */
        { 170.0, 340.0, 1.0, 0.0, 0.0, 0.0 },                           /* 6: d=vt/2 */
        { 340.0, 0.68, 500.0, 0.0, 0.0, 0.0 },                          /* 7: v=Lf */
        { 547.945205479452, 500.0, 340.0, 29.75, 0.0, 0.0 },            /* 8: Doppler approach */
        { 1320.0, 3.0, 440.0, 0.0, 0.0, 0.0 },                          /* 9: fn=n*f1 */
        { 1750.0 / (4.0 * PHYS_PI * 4.0), 1750.0, 2.0, 0.0, 0.0, 0.0 }, /* 10: E=P/(4pir^2) */
        { 12.0, 24.0, 0.0, 0.0, 0.0, 0.0 },                             /* 11: f=r/2 */
        { 10.0, 30.0, 15.0, 0.0, 0.0, 0.0 },                            /* 12: 1/f=1/do+1/di */
        { -2.0, 4.0, 15.0, 30.0, 0.0, 0.0 },                            /* 13: hi/ho=-di/do */
        { 1.5, 2.0e8, 0.0, 0.0, 0.0, 0.0 },                             /* 14: n=3e8/v */
        { 6.0e-7, 3.0e-3, 4.0e-4, 2.0, 0.0, 0.0 },                      /* 15: Young Lmb=xd/L */
        { 4.8e-19, 3.0, 0.0, 0.0, 0.0, 0.0 },                           /* 16: q=n*1.6e-19 */
        { 90.0, 1.0e-4, 1.0e-4, 1.0, 0.0, 0.0 },                        /* 17: Coulomb F=kq1q2/r^2 */
        { 250.0, 0.5, 2.0e-3, 0.0, 0.0, 0.0 },                          /* 18: E=F/q */
        { 24.0, 2.0, 12.0, 0.0, 0.0, 0.0 },                             /* 19: W=q*V */
        { 5.0e-6, 6.0e-5, 12.0, 0.0, 0.0, 0.0 },                        /* 20: C=q/V */
        { 100.0, 2.0, 300.0, 200.0, 2.0, 600.0 },                       /* 21: Combined Gas Law */
        { 498.84, 10.0, 2.0, 300.0, 0.0, 0.0 },                         /* 22: Ideal Gas Law PV=nRT */
        { 100.0, 25.0, 60.0, 0.0, 0.0, 0.0 },                           /* 23: Malus I2=I1*cos^2(th) */
        { 1.0, 30.0, 1.5, 19.47122063449069, 0.0, 0.0 },                /* 24: Snell n1sin1=n2sin2 */
        { 2.0 * PHYS_PI * sqrt(0.98 / 9.8), 0.98, 9.8, 0.0, 0.0, 0.0 }, /* 25: Pendulum T=2pi*sqrt(l/g) */
        { 200000.0, 2.0e-6, 0.3, 0.0, 0.0, 0.0 },                       /* 26: Point Charge E=k|q|/r^2 */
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

    /* 2. End-to-end exact formatted string tests across ALL 21 formulas (exam values) */
    check_exam_str("exam_F1_P",      0,  0, NULL,  "10",   "40",   NULL,  "0.25");
    check_exam_str("exam_F2_V2",     1,  3, "100", "6",    "20",   NULL,  "30");
    check_exam_str("exam_F3_F2",     2,  2, "30",  "0.01", NULL,   "0.5", "1500");
    check_exam_str("exam_F4_Fb",     3,  0, NULL,  "48",   "12",   NULL,  "36");
    check_exam_str("exam_F5_x",      4,  2, "2",   "200",  NULL,   NULL,  "0.01");
    check_exam_str("exam_F6_T",      5,  0, NULL,  "6.8",  "680",  NULL,  "0.01");
    check_exam_str("exam_F7_d",      6,  0, NULL,  "340",  "4",    NULL,  "680");
    check_exam_str("exam_F8_v",      7,  0, NULL,  "2",    "340",  NULL,  "680");
    check_exam_str("exam_F9_fd",     8,  0, NULL,  "300",  "340",  "40",  "340");
    check_exam_str("exam_F10_fn",    9,  0, NULL,  "3",    "90",   NULL,  "270");
    check_exam_str("exam_F11_E",    10,  0, NULL,  "1256.6370614359173", "2", NULL, "25");
    check_exam_str("exam_F12_f",    11,  0, NULL,  "60",   NULL,   NULL,  "30");
    check_exam_str("exam_F13_di",   12,  2, "10",  "30",   NULL,   NULL,  "15");
    check_exam_str("exam_F13_virt", 12,  2, "12",  "6",    NULL,   NULL,  "-12");
    check_exam_str("exam_F14_hi",   13,  0, NULL,  "4",    "15",   "5",   "-12");
    check_exam_str("exam_F15_v",    14,  1, "2",   NULL,   NULL,   NULL,  "1.5E8");
    check_exam_str("exam_F16_lmb",  15,  0, NULL,  "0.003","0.0004","2",  "6E-7");
    check_exam_str("exam_F17_q",    16,  0, NULL,  "2",    NULL,   NULL,  "3.2E-19");
    check_exam_str("exam_F18_bug",  17,  0, NULL,  "4E-6", "2E-6", "0.3", "0.8");
    check_exam_str("exam_F18_big",  17,  0, NULL,  "4",    "1",    "3",   "4E9");
    check_exam_str("exam_F18_negF", 17,  0, NULL,  "2E-6", "-3E-6","0.3", "-0.6");
    check_exam_str("exam_F18_r",    17,  3, "-0.6","2E-6", "-3E-6",NULL,  "0.3");
    check_exam_str("exam_F19_E",    18,  0, NULL,  "540",  "2",    NULL,  "270");
    check_exam_str("exam_F20_W",    19,  0, NULL,  "3",    "12",   NULL,  "36");
    check_exam_str("exam_F21_C",    20,  0, NULL,  "3",    "12",   NULL,  "0.25");
    check_exam_str("exam_F22_PV",   22,  0, NULL,  "10",   "2",    "300", "498.84");
    check_exam_str("exam_F23_I2",   23,  1, "100", NULL,   "60",   NULL,  "25");
    check_exam_str("exam_F23_th",   23,  2, "100", "25",   NULL,   NULL,  "60");
    check_exam_str("exam_F24_th2",  24,  3, "1",   "30",   "1.5",  NULL,  "19.4712");
    check_exam_str("exam_F25_T",    25,  0, NULL,  "0.98", "9.8",  NULL,  "1.98692");
    check_exam_str("exam_F25_l",    25,  1, "2",   NULL,   "9.8",  NULL,  "0.992948");
    check_exam_str("exam_F25_g",    25,  2, "2",   "1",    NULL,   NULL,  "9.8696");
    check_exam_str("exam_F26_E",    26,  0, NULL,  "2E-6", "0.3",  NULL,  "200000");
    check_exam_str("exam_F26_Eneg", 26,  0, NULL,  "-2E-6","0.3",  NULL,  "200000");
    check_exam_str("exam_F26_q",    26,  1, "200000", NULL,"0.3",  NULL,  "2E-6");
    check_exam_str("exam_F26_r",    26,  2, "200000","2E-6",NULL,  NULL,  "0.3");

    /* 2b. New 6-var Combined Gas Law & Malus/Snell/Pendulum/Point-Charge guards */
    {
        double ans = 0.0;
        static const double p_neg[MAX_VARS] = { 0.0, -1.0, 9.8, 0.0, 0.0, 0.0 };
        static const double p_g0[MAX_VARS]  = { 0.0, 1.0, 0.0, 0.0, 0.0, 0.0 };
        static const double p_t0[MAX_VARS]  = { 0.0, 1.0, 9.8, 0.0, 0.0, 0.0 };
        check_err("pend_neg_l", formula_solve(25, p_neg, 0, &ans), SOLVE_ERR_DOM);
        check_err("pend_g0",    formula_solve(25, p_g0,  0, &ans), SOLVE_ERR_DIV0);
        check_err("pend_T0",    formula_solve(25, p_t0,  2, &ans), SOLVE_ERR_DIV0);

        static const double e_r0[MAX_VARS]  = { 0.0, 2.0e-6, 0.0, 0.0, 0.0, 0.0 };
        static const double e_neg[MAX_VARS] = { -10.0, 2.0e-6, 0.0, 0.0, 0.0, 0.0 };
        check_err("ptE_r0",     formula_solve(26, e_r0,  0, &ans), SOLVE_ERR_DIV0);
        check_err("ptE_negE",   formula_solve(26, e_neg, 2, &ans), SOLVE_ERR_DOM);
        static const double cg[MAX_VARS] = { 100.0, 2.0, 300.0, 200.0, 0.0, 600.0 };
        check_err("comb_gas_V2_ok", formula_solve(21, cg, 4, &ans), SOLVE_OK);
        format_double(ans, g_buf, sizeof(g_buf));
        if (strcmp(g_buf, "2") != 0) {
            printf("FAIL [comb_gas_V2]: got '%s', expected '2'\n", g_buf);
            failures++;
        }
        static const double cg_t0[MAX_VARS] = { 100.0, 2.0, 0.0, 200.0, 0.0, 600.0 };
        check_err("comb_gas_T1_0", formula_solve(21, cg_t0, 4, &ans), SOLVE_ERR_DIV0);

        static const double mal_hi[MAX_VARS] = { 100.0, 150.0, 0.0, 0.0, 0.0, 0.0 };
        static const double mal_neg[MAX_VARS] = { 100.0, -5.0, 0.0, 0.0, 0.0, 0.0 };
        check_err("malus_gt1", formula_solve(23, mal_hi, 2, &ans), SOLVE_ERR_MALUS);
        check_err("malus_neg", formula_solve(23, mal_neg, 2, &ans), SOLVE_ERR_MALUS);

        static const double sn_tir[MAX_VARS] = { 1.5, 60.0, 1.0, 0.0, 0.0, 0.0 };
        check_err("snell_tir", formula_solve(24, sn_tir, 3, &ans), SOLVE_ERR_TIR);
    }

    /* 3. Error guards: division by zero & negative sqrt */
    {
        double ans = 0.0;
        double z[MAX_VARS] = { 0.0, 10.0, 0.0, 0.0 };
        check_err("div0_pressure", formula_solve(0, z, 0, &ans), SOLVE_ERR_DIV0);
        double d0[MAX_VARS] = { 0.0, 440.0, 340.0, 340.0 };
        check_err("div0_doppler", formula_solve(8, d0, 0, &ans), SOLVE_ERR_DIV0);
        double m0[MAX_VARS] = { 10.0, 10.0, 0.0, 0.0 };
        check_err("div0_mirror_eq", formula_solve(12, m0, 2, &ans), SOLVE_ERR_DIV0);
        double mr0[MAX_VARS] = { 0.0, 0.0, 15.0, 0.0 };
        check_err("div0_mirror_do0", formula_solve(12, mr0, 0, &ans), SOLVE_ERR_DIV0);
        double mr1[MAX_VARS] = { 0.0, 10.0, 0.0, 0.0 };
        check_err("div0_mirror_di0", formula_solve(12, mr1, 0, &ans), SOLVE_ERR_DIV0);
        double mr2[MAX_VARS] = { 0.0, 0.0, 15.0, 0.0 };
        check_err("div0_mirror_f0", formula_solve(12, mr2, 2, &ans), SOLVE_ERR_DIV0);
        double neg_e[MAX_VARS] = { 10.0, -50.0, 0.0, 0.0 };
        check_err("dom_illum", formula_solve(10, neg_e, 2, &ans), SOLVE_ERR_DOM);
        double neg_c[MAX_VARS] = { 0.6, 2.0e-6, -3.0e-6, 0.0 };
        check_err("dom_coulomb_r", formula_solve(17, neg_c, 3, &ans), SOLVE_ERR_DOM);
    }

    /* 4. Parser tests */
    check_parse("1.6E-19", 1, 1.6e-19);
    check_parse("4E-6", 1, 4.0e-6);
    check_parse("3e8", 1, 3.0e8);
    check_parse("-12", 1, -12.0);
    check_parse("-0.05", 1, -0.05);
    check_parse(".5", 1, 0.5);
    check_parse("0", 1, 0.0);
    check_parse("", 0, 0.0);
    check_parse("-", 0, 0.0);
    check_parse(".", 0, 0.0);
    check_parse("1E", 0, 0.0);
    check_parse("1E-", 0, 0.0);
    check_parse("12abc", 0, 0.0);

    /* 5. Exact formatter tests (required exam values + carry/rounding edges) */
    check_fmt(0.0, "0");
    check_fmt(-0.0, "0");
    check_fmt(0.8, "0.8");
    check_fmt(0.25, "0.25");
    check_fmt(0.01, "0.01");
    check_fmt(-12.0, "-12");
    check_fmt(30.0, "30");
    check_fmt(680.0, "680");
    check_fmt(1500.0, "1500");
    check_fmt(1.5e8, "1.5E8");
    check_fmt(4.0e9, "4E9");
    check_fmt(3.2e-19, "3.2E-19");
    check_fmt(36.0, "36");
    check_fmt(270.0, "270");
    check_fmt(1.6e-19, "1.6E-19");
    check_fmt(3.0e8, "3E8");
    check_fmt(9.0e9, "9E9");
    check_fmt(482.172524, "482.173");
    check_fmt(5.0e-7, "5E-7");
    check_fmt(1e-3, "0.001");
    check_fmt(9.99e-4, "9.99E-4");
    check_fmt(0.9999999, "1");
    check_fmt(999999.9, "1E6");
    check_fmt(9.999999e8, "1E9");
    check_fmt(NAN, "ERR");
    check_fmt(INFINITY, "ERR");

    /* 6. Instant Unit Converter tests (all 9 conversions + guards + Coulomb e2e) */
    {
        static const struct {
            int id;
            const char *in_s;
            const char *expect;
        } unit_cases[UNIT_CONV_COUNT] = {
            { 0,  "30",  "0.3"    }, /* cm -> m */
            { 1,  "25",  "0.025"  }, /* mm -> m */
            { 2,  "500", "5E-7"   }, /* nm -> m */
            { 3,  "4",   "4E-6"   }, /* uC -> C */
            { 4,  "7",   "7E-9"   }, /* nC -> C */
            { 5,  "2.5", "2500"   }, /* km/kHz/kV -> base */
            { 6,  "3.2", "3.2E6"  }, /* MHz -> Hz */
            { 7,  "250", "0.25"   }, /* mL -> L */
            { 8,  "27",  "300.15" }, /* C -> K */
            { 9,  "4.7", "4.7E-6" }, /* uF -> F */
            { 10, "500", "0.05"   }, /* cm^2 -> m^2 */
        };
        for (int i = 0; i < UNIT_CONV_COUNT; i++) {
            int ok = unit_convert_str(unit_cases[i].id, unit_cases[i].in_s, g_buf, sizeof(g_buf));
            if (!ok) {
                printf("FAIL [unit %d]: conversion returned 0\n", i);
                failures++;
            } else if (strcmp(g_buf, unit_cases[i].expect) != 0) {
                printf("FAIL [unit %d]: '%s' -> got '%s', expected '%s'\n",
                       i, unit_cases[i].in_s, g_buf, unit_cases[i].expect);
                failures++;
            }
        }
        /* Negative/invalid guards */
        if (unit_convert_str(-1, "10", g_buf, sizeof(g_buf)) != 0 ||
            unit_convert_str(UNIT_CONV_COUNT, "10", g_buf, sizeof(g_buf)) != 0 ||
            unit_convert_str(0, "", g_buf, sizeof(g_buf)) != 0 ||
            unit_convert_str(0, "abc", g_buf, sizeof(g_buf)) != 0) {
            printf("FAIL [unit guards]: invalid input accepted\n");
            failures++;
        }
        /* End-to-end: convert 4 uC, 2 uC, 30 cm -> feed into Coulomb -> 0.8 N */
        if (!unit_convert_str(3, "4", g_c1, sizeof(g_c1)) ||
            !unit_convert_str(3, "2", g_c2, sizeof(g_c2)) ||
            !unit_convert_str(0, "30", g_c3, sizeof(g_c3))) {
            printf("FAIL [unit->coulomb]: conversion failed\n");
            failures++;
        } else {
            check_exam_str("e2e_unit_coulomb", 17, 0, NULL, g_c1, g_c2, g_c3, "0.8");
        }
        /* End-to-end: convert 4.7 uF -> feed into C=q/V with V=10 -> q = 4.7E-5 C */
        if (!unit_convert_str(9, "4.7", g_c1, sizeof(g_c1))) {
            printf("FAIL [unit->cap]: conversion failed\n");
            failures++;
        } else {
            check_exam_str("e2e_unit_cap", 20, 1, g_c1, NULL, "10", NULL, "4.7E-5");
        }
    }

    if (failures == 0) {
        printf("ALL TESTS PASSED (%d round-trips + 32 exam exact-string cases + 11 unit convs + guards + parser/formatter)\n",
               total_cases);
        return 0;
    }
    printf("FAILED: %d errors\n", failures);
    return 1;
}
