#include "formulas.h"
#include <math.h>

const formula_t FORMULAS[FORMULA_COUNT] = {
    {
        0, "ف1", "الضغط", "P = F / A", "P=F/A", 3,
        {
            { "الضغط", "P", "Pa" },
            { "القوة", "F", "N" },
            { "المساحة", "A", "m^2" },
        }
    },
    {
        1, "ف1", "قانون بويل", "P1 * V1 = P2 * V2", "P1V1=P2V2", 4,
        {
            { "الضغط الأول", "P1", "Pa" },
            { "الحجم الأول", "V1", "L" },
            { "الضغط الثاني", "P2", "Pa" },
            { "الحجم الثاني", "V2", "L" },
        }
    },
    {
        2, "ف1", "مبدأ باسكال", "F1 / A1 = F2 / A2", "F1/A1=F2/A2", 4,
        {
            { "القوة الأولى", "F1", "N" },
            { "المساحة الأولى", "A1", "m^2" },
            { "القوة الثانية", "F2", "N" },
            { "المساحة الثانية", "A2", "m^2" },
        }
    },
    {
        3, "ف1", "قوة الطفو", "Fb = Fg - Fapp", "Fb=Fg-Fapp", 3,
        {
            { "الطفو", "Fb", "N" },
            { "بالهواء", "Fg", "N" },
            { "بالماء", "Fapp", "N" },
        }
    },
    {
        4, "ف2", "قانون هوك", "F = k * x", "F=k*x", 3,
        {
            { "القوة", "F", "N" },
            { "ثابت النابض", "k", "N/m" },
            { "الاستطالة", "x", "m" },
        }
    },
    {
        5, "ف2", "الزمن الدوري للموجة", "T = lambda / v", "T=L/v", 3,
        {
            { "الزمن الدوري", "T", "s" },
            { "الطول الموجي", "L", "m" },
            { "السرعة", "v", "m/s" },
        }
    },
    {
        6, "ف3", "مسافة الصدى", "d = (v * t) / 2", "d=vt/2", 3,
        {
            { "المسافة", "d", "m" },
            { "سرعة الصوت", "v", "m/s" },
            { "الزمن الكلي", "t", "s" },
        }
    },
    {
        7, "ف3", "سرعة الموجة", "v = lambda * f", "v=L*f", 3,
        {
            { "السرعة", "v", "m/s" },
            { "الطول الموجي", "L", "m" },
            { "التردد", "f", "Hz" },
        }
    },
    {
        8, "ف3", "دوبلر (اقتراب)", "fd = fs * v / (v - vs)", "fd=fs*v/(v-vs)", 4,
        {
            { "التردد المسموع", "fd", "Hz" },
            { "تردد المصدر", "fs", "Hz" },
            { "سرعة الصوت", "v", "m/s" },
            { "سرعة المصدر", "vs", "m/s" },
        }
    },
    {
        9, "ف3", "الرنين المفتوح", "fn = n * f1", "fn=n*f1", 3,
        {
            { "تردد الرنين", "fn", "Hz" },
            { "رقم النغمة", "n", "#" },
            { "التردد الأساسي", "f1", "Hz" },
        }
    },
    {
        10, "ف4", "الاستضاءة", "E = P / (4 * pi * r^2)", "E=P/4pir^2", 3,
        {
            { "الاستضاءة", "E", "Lx" },
            { "التدفق الضوئي", "P", "lm" },
            { "البعد", "r", "m" },
        }
    },
    {
        11, "ف5", "البعد البؤري للمرآة", "f = r / 2", "f=r/2", 2,
        {
            { "البعد البؤري", "f", "cm" },
            { "نصف القطر", "r", "cm" },
        }
    },
    {
        12, "ف5-6", "المرايا والعدسات", "1/f = 1/do + 1/di", "1/f=1/do+1/di", 3,
        {
            { "البعد البؤري", "f", "cm" },
            { "بعد الجسم", "do", "cm" },
            { "بعد الصورة", "di", "cm" },
        }
    },
    {
        13, "ف6", "التكبير", "hi / ho = -di / do", "hi/ho=-di/do", 4,
        {
            { "طول الصورة", "hi", "cm" },
            { "طول الجسم", "ho", "cm" },
            { "بعد الصورة", "di", "cm" },
            { "بعد الجسم", "do", "cm" },
        }
    },
    {
        14, "ف6", "معامل الانكسار", "n = (3e8) / v", "n=c/v", 2,
        {
            { "معامل الانكسار", "n", "-" },
            { "سرعة الضوء", "v", "m/s" },
        }
    },
    {
        15, "ف7", "شقي يونغ", "lambda = (x * d) / L", "Lmb=xd/L", 4,
        {
            { "الطول الموجي", "Lmb", "m" },
            { "المسافة بين هدبين", "x", "m" },
            { "البعد بين الشقين", "d", "m" },
            { "بعد الشاشة", "L", "m" },
        }
    },
    {
        16, "ف8", "تكمية الشحنة", "q = n * 1.6e-19", "q=n*e", 2,
        {
            { "الشحنة الكهربائية", "q", "C" },
            { "عدد الإلكترونات", "n", "#" },
        }
    },
    {
        17, "ف8", "قانون كولوم", "F = 9e9 * q1 * q2 / (r^2)", "F=kq1q2/r^2", 4,
        {
            { "القوة الكهربائية", "F", "N" },
            { "الشحنة الأولى", "q1", "C" },
            { "الشحنة الثانية", "q2", "C" },
            { "المسافة", "r", "m" },
        }
    },
    {
        18, "ف9", "شدة المجال الكهربائي", "E = F / q", "E=F/q", 3,
        {
            { "شدة المجال", "E", "N/C" },
            { "القوة", "F", "N" },
            { "الشحنة", "q", "C" },
        }
    },
    {
        19, "ف9", "الشغل والجهد", "W = q * V", "W=q*V", 3,
        {
            { "الشغل الكهربائي", "W", "J" },
            { "الشحنة", "q", "C" },
            { "فرق الجهد", "V", "V" },
        }
    },
    {
        20, "ف9", "سعة المكثف", "C = q / V", "C=q/V", 3,
        {
            { "السعة الكهربائية", "C", "F" },
            { "الشحنة", "q", "C" },
            { "فرق الجهد", "V", "V" },
        }
    },
    {
        21, "ف1", "القانون العام للغازات", "P1*V1/T1 = P2*V2/T2", "P1V1/T1=P2V2/T2", 6,
        {
            { "ضغط 1", "P1", "kPa" },
            { "حجم 1", "V1", "L" },
            { "حرارة 1", "T1", "K" },
            { "ضغط 2", "P2", "kPa" },
            { "حجم 2", "V2", "L" },
            { "حرارة 2", "T2", "K" },
        }
    },
    {
        22, "ف1", "قانون الغاز المثالي", "P * V = n * R * T  (R=8.314)", "PV=nRT", 4,
        {
            { "الضغط", "P", "kPa" },
            { "الحجم", "V", "L" },
            { "المولات", "n", "mol" },
            { "الحرارة", "T", "K" },
        }
    },
    {
        23, "ف4", "قانون مالوس للاستقطاب", "I2 = I1 * cos^2(theta)", "I2=I1cos^2(th)", 3,
        {
            { "الشدة الأولى", "I1", "I" },
            { "الشدة الثانية", "I2", "I" },
            { "الزاوية", "th", "deg" },
        }
    },
    {
        24, "ف6", "قانون سنل للانكسار", "n1 * sin(th1) = n2 * sin(th2)", "n1sin1=n2sin2", 4,
        {
            { "معامل 1", "n1", "-" },
            { "زاوية السقوط", "th1", "deg" },
            { "معامل 2", "n2", "-" },
            { "زاوية الانكسار", "th2", "deg" },
        }
    },
    {
        25, "ف2", "الزمن الدوري للبندول", "T = 2 * pi * sqrt(l / g)  (g=9.8)", "T=2pi*sqrt(l/g)", 3,
        {
            { "الزمن الدوري", "T", "s" },
            { "طول البندول", "l", "m" },
            { "تسارع الجاذبية", "g", "m/s^2" },
        }
    },
    {
        26, "ف9", "المجال لشحنة نقطية", "E = 9e9 * |q| / r^2", "E=kq/r^2", 3,
        {
            { "شدة المجال", "E", "N/C" },
            { "الشحنة", "q", "C" },
            { "البعد", "r", "m" },
        }
    },
};

static int finish(double res, double *out)
{
    if (!isfinite(res)) return SOLVE_ERR_NAN;
    *out = res;
    return SOLVE_OK;
}

int formula_solve(int fid, const double v[MAX_VARS], int u, double *out)
{
    if (fid < 0 || fid >= FORMULA_COUNT || !v || !out) return SOLVE_ERR_ID;
    if (u < 0 || u >= FORMULAS[fid].var_count) return SOLVE_ERR_ID;

    switch (fid) {
    case 0: /* P = F / A */
        if (u == 0) return (v[2] == 0.0) ? SOLVE_ERR_DIV0 : finish(v[1] / v[2], out);
        if (u == 1) return finish(v[0] * v[2], out);
        return (v[0] == 0.0) ? SOLVE_ERR_DIV0 : finish(v[1] / v[0], out);

    case 1: /* P1 * V1 = P2 * V2 */
        if (u == 0) return (v[1] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[2] * v[3]) / v[1], out);
        if (u == 1) return (v[0] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[2] * v[3]) / v[0], out);
        if (u == 2) return (v[3] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[0] * v[1]) / v[3], out);
        return (v[2] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[0] * v[1]) / v[2], out);

    case 2: /* F1 / A1 = F2 / A2 */
        if (u == 0) return (v[3] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[2] * v[1]) / v[3], out);
        if (u == 1) return (v[2] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[0] * v[3]) / v[2], out);
        if (u == 2) return (v[1] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[0] * v[3]) / v[1], out);
        return (v[0] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[2] * v[1]) / v[0], out);

    case 3: /* Fb = Wa - Ww */
        if (u == 0) return finish(v[1] - v[2], out);
        if (u == 1) return finish(v[0] + v[2], out);
        return finish(v[1] - v[0], out);

    case 4: /* F = k * x */
        if (u == 0) return finish(v[1] * v[2], out);
        if (u == 1) return (v[2] == 0.0) ? SOLVE_ERR_DIV0 : finish(v[0] / v[2], out);
        return (v[1] == 0.0) ? SOLVE_ERR_DIV0 : finish(v[0] / v[1], out);

    case 5: /* T = lambda / v */
        if (u == 0) return (v[2] == 0.0) ? SOLVE_ERR_DIV0 : finish(v[1] / v[2], out);
        if (u == 1) return finish(v[0] * v[2], out);
        return (v[0] == 0.0) ? SOLVE_ERR_DIV0 : finish(v[1] / v[0], out);

    case 6: /* d = (v * t) / 2 */
        if (u == 0) return finish((v[1] * v[2]) * 0.5, out);
        if (u == 1) return (v[2] == 0.0) ? SOLVE_ERR_DIV0 : finish((2.0 * v[0]) / v[2], out);
        return (v[1] == 0.0) ? SOLVE_ERR_DIV0 : finish((2.0 * v[0]) / v[1], out);

    case 7: /* v = lambda * f */
        if (u == 0) return finish(v[1] * v[2], out);
        if (u == 1) return (v[2] == 0.0) ? SOLVE_ERR_DIV0 : finish(v[0] / v[2], out);
        return (v[1] == 0.0) ? SOLVE_ERR_DIV0 : finish(v[0] / v[1], out);

    case 8: /* fd = fs * v / (v - vs) */
        if (u == 0) {
            double denom = v[2] - v[3];
            return (denom == 0.0) ? SOLVE_ERR_DIV0 : finish((v[1] * v[2]) / denom, out);
        }
        if (u == 1) return (v[2] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[0] * (v[2] - v[3])) / v[2], out);
        if (u == 2) {
            double denom = v[0] - v[1];
            return (denom == 0.0) ? SOLVE_ERR_DIV0 : finish((v[0] * v[3]) / denom, out);
        }
        return (v[0] == 0.0) ? SOLVE_ERR_DIV0 : finish(v[2] - (v[1] * v[2]) / v[0], out);

    case 9: /* fn = n * f1 */
        if (u == 0) return finish(v[1] * v[2], out);
        if (u == 1) return (v[2] == 0.0) ? SOLVE_ERR_DIV0 : finish(v[0] / v[2], out);
        return (v[1] == 0.0) ? SOLVE_ERR_DIV0 : finish(v[0] / v[1], out);

    case 10: /* E = P / (4 * pi * r^2) */
        if (u == 0) {
            if (v[2] == 0.0) return SOLVE_ERR_DIV0;
            return finish(v[1] / (4.0 * PHYS_PI * v[2] * v[2]), out);
        }
        if (u == 1) return finish(v[0] * 4.0 * PHYS_PI * v[2] * v[2], out);
        {
            if (v[0] == 0.0) return SOLVE_ERR_DIV0;
            double r2 = v[1] / (4.0 * PHYS_PI * v[0]);
            if (r2 < 0.0) return SOLVE_ERR_DOM;
            return finish(sqrt(r2), out);
        }

    case 11: /* f = r / 2 */
        if (u == 0) return finish(v[1] * 0.5, out);
        return finish(2.0 * v[0], out);

    case 12: /* 1/f = 1/do + 1/di */
        if (u == 0) {
            if (v[1] == 0.0 || v[2] == 0.0) return SOLVE_ERR_DIV0;
            double denom = v[1] + v[2];
            return (denom == 0.0) ? SOLVE_ERR_DIV0 : finish((v[1] * v[2]) / denom, out);
        }
        if (u == 1) {
            if (v[0] == 0.0 || v[2] == 0.0) return SOLVE_ERR_DIV0;
            double denom = v[2] - v[0];
            return (denom == 0.0) ? SOLVE_ERR_DIV0 : finish((v[0] * v[2]) / denom, out);
        }
        {
            if (v[0] == 0.0 || v[1] == 0.0) return SOLVE_ERR_DIV0;
            double denom = v[1] - v[0];
            return (denom == 0.0) ? SOLVE_ERR_DIV0 : finish((v[0] * v[1]) / denom, out);
        }

    case 13: /* hi / ho = -di / do */
        if (u == 0) return (v[3] == 0.0) ? SOLVE_ERR_DIV0 : finish((-v[2] * v[1]) / v[3], out);
        if (u == 1) return (v[2] == 0.0) ? SOLVE_ERR_DIV0 : finish((-v[0] * v[3]) / v[2], out);
        if (u == 2) return (v[1] == 0.0) ? SOLVE_ERR_DIV0 : finish((-v[0] * v[3]) / v[1], out);
        return (v[0] == 0.0) ? SOLVE_ERR_DIV0 : finish((-v[2] * v[1]) / v[0], out);

    case 14: /* n = c / v */
        if (u == 0) return (v[1] == 0.0) ? SOLVE_ERR_DIV0 : finish(PHYS_C / v[1], out);
        return (v[0] == 0.0) ? SOLVE_ERR_DIV0 : finish(PHYS_C / v[0], out);

    case 15: /* lambda = (x * d) / L */
        if (u == 0) return (v[3] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[1] * v[2]) / v[3], out);
        if (u == 1) return (v[2] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[0] * v[3]) / v[2], out);
        if (u == 2) return (v[1] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[0] * v[3]) / v[1], out);
        return (v[0] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[1] * v[2]) / v[0], out);

    case 16: /* q = n * 1.6e-19 */
        if (u == 0) return finish(v[1] * PHYS_E, out);
        return finish(v[0] / PHYS_E, out);

    case 17: /* F = 9e9 * q1 * q2 / r^2 */
        if (u == 0) {
            if (v[3] == 0.0) return SOLVE_ERR_DIV0;
            return finish((PHYS_K * v[1] * v[2]) / (v[3] * v[3]), out);
        }
        if (u == 1) {
            if (v[2] == 0.0) return SOLVE_ERR_DIV0;
            return finish((v[0] * v[3] * v[3]) / (PHYS_K * v[2]), out);
        }
        if (u == 2) {
            if (v[1] == 0.0) return SOLVE_ERR_DIV0;
            return finish((v[0] * v[3] * v[3]) / (PHYS_K * v[1]), out);
        }
        {
            if (v[0] == 0.0) return SOLVE_ERR_DIV0;
            double r2 = (PHYS_K * v[1] * v[2]) / v[0];
            if (r2 < 0.0) return SOLVE_ERR_DOM;
            return finish(sqrt(r2), out);
        }

    case 18: /* E = F / q */
        if (u == 0) return (v[2] == 0.0) ? SOLVE_ERR_DIV0 : finish(v[1] / v[2], out);
        if (u == 1) return finish(v[0] * v[2], out);
        return (v[0] == 0.0) ? SOLVE_ERR_DIV0 : finish(v[1] / v[0], out);

    case 19: /* W = q * V */
        if (u == 0) return finish(v[1] * v[2], out);
        if (u == 1) return (v[2] == 0.0) ? SOLVE_ERR_DIV0 : finish(v[0] / v[2], out);
        return (v[1] == 0.0) ? SOLVE_ERR_DIV0 : finish(v[0] / v[1], out);

    case 20: /* C = q / V */
        if (u == 0) return (v[2] == 0.0) ? SOLVE_ERR_DIV0 : finish(v[1] / v[2], out);
        if (u == 1) return finish(v[0] * v[2], out);
        return (v[0] == 0.0) ? SOLVE_ERR_DIV0 : finish(v[1] / v[0], out);

    case 21: /* P1 * V1 / T1 = P2 * V2 / T2 (v: P1, V1, T1, P2, V2, T2) */
        if (u != 2 && v[2] == 0.0) return SOLVE_ERR_DIV0;
        if (u != 5 && v[5] == 0.0) return SOLVE_ERR_DIV0;
        if (u == 0) return (v[1] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[3] * v[4] * v[2]) / (v[5] * v[1]), out);
        if (u == 1) return (v[0] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[3] * v[4] * v[2]) / (v[5] * v[0]), out);
        if (u == 2) return (v[3] == 0.0 || v[4] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[0] * v[1] * v[5]) / (v[3] * v[4]), out);
        if (u == 3) return (v[4] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[0] * v[1] * v[5]) / (v[2] * v[4]), out);
        if (u == 4) return (v[3] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[0] * v[1] * v[5]) / (v[2] * v[3]), out);
        return (v[0] == 0.0 || v[1] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[3] * v[4] * v[2]) / (v[0] * v[1]), out);

    case 22: /* P * V = n * R * T (R = 8.314 kPa*L/(mol*K)) */
        if (u == 0) return (v[1] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[2] * PHYS_R * v[3]) / v[1], out);
        if (u == 1) return (v[0] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[2] * PHYS_R * v[3]) / v[0], out);
        if (u == 2) return (v[3] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[0] * v[1]) / (PHYS_R * v[3]), out);
        return (v[2] == 0.0) ? SOLVE_ERR_DIV0 : finish((v[0] * v[1]) / (v[2] * PHYS_R), out);

    case 23: /* Malus: I2 = I1 * cos^2(theta) with theta in degrees */
        if (u == 0) {
            double c = cos(v[2] * PHYS_PI / 180.0);
            double c2 = c * c;
            return (c2 < 1e-12) ? SOLVE_ERR_DIV0 : finish(v[1] / c2, out);
        }
        if (u == 1) {
            double c = cos(v[2] * PHYS_PI / 180.0);
            return finish(v[0] * c * c, out);
        }
        {
            if (v[0] == 0.0) return SOLVE_ERR_DIV0;
            double ratio = v[1] / v[0];
            if (ratio < -1e-12 || ratio > 1.0 + 1e-12) return SOLVE_ERR_MALUS;
            if (ratio < 0.0) ratio = 0.0;
            if (ratio > 1.0) ratio = 1.0;
            return finish(acos(sqrt(ratio)) * 180.0 / PHYS_PI, out);
        }

    case 24: /* Snell: n1 * sin(th1) = n2 * sin(th2) with angles in degrees */
        if (u == 0) {
            double s1 = sin(v[1] * PHYS_PI / 180.0);
            if (fabs(s1) < 1e-12) return SOLVE_ERR_DIV0;
            return finish((v[2] * sin(v[3] * PHYS_PI / 180.0)) / s1, out);
        }
        if (u == 1) {
            if (v[0] == 0.0) return SOLVE_ERR_DIV0;
            double s = (v[2] * sin(v[3] * PHYS_PI / 180.0)) / v[0];
            if (fabs(s) > 1.0 + 1e-12) return SOLVE_ERR_TIR;
            if (s < -1.0) s = -1.0;
            if (s > 1.0) s = 1.0;
            return finish(asin(s) * 180.0 / PHYS_PI, out);
        }
        if (u == 2) {
            double s2 = sin(v[3] * PHYS_PI / 180.0);
            if (fabs(s2) < 1e-12) return SOLVE_ERR_DIV0;
            return finish((v[0] * sin(v[1] * PHYS_PI / 180.0)) / s2, out);
        }
        {
            if (v[2] == 0.0) return SOLVE_ERR_DIV0;
            double s = (v[0] * sin(v[1] * PHYS_PI / 180.0)) / v[2];
            if (fabs(s) > 1.0 + 1e-12) return SOLVE_ERR_TIR;
            if (s < -1.0) s = -1.0;
            if (s > 1.0) s = 1.0;
            return finish(asin(s) * 180.0 / PHYS_PI, out);
        }

    case 25: /* Pendulum: T = 2 * pi * sqrt(l / g) (v: T, l, g) */
        if (u == 0) {
            if (v[2] == 0.0) return SOLVE_ERR_DIV0;
            double ratio = v[1] / v[2];
            if (ratio < 0.0) return SOLVE_ERR_DOM;
            return finish(2.0 * PHYS_PI * sqrt(ratio), out);
        }
        if (u == 1) {
            double k = v[0] / (2.0 * PHYS_PI);
            return finish(v[2] * k * k, out);
        }
        {
            if (v[0] == 0.0) return SOLVE_ERR_DIV0;
            double k = (2.0 * PHYS_PI) / v[0];
            return finish(v[1] * k * k, out);
        }

    case 26: /* Point charge electric field: E = 9e9 * |q| / r^2 (v: E, q, r) */
        if (u == 0) {
            if (v[2] == 0.0) return SOLVE_ERR_DIV0;
            return finish((PHYS_K * fabs(v[1])) / (v[2] * v[2]), out);
        }
        if (u == 1) {
            return finish((v[0] * v[2] * v[2]) / PHYS_K, out);
        }
        {
            if (v[0] == 0.0) return SOLVE_ERR_DIV0;
            double r2 = (PHYS_K * fabs(v[1])) / v[0];
            if (r2 < 0.0) return SOLVE_ERR_DOM;
            return finish(sqrt(r2), out);
        }

    default:
        return SOLVE_ERR_ID;
    }
}
