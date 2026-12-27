# PHYSOLV — Arabic Physics 3-1 Formula Solver for Casio fx-CG50

`PHYSOLV` is an Arabic Dark-Mode formula solver add-in (`.g3a`) for the **Casio fx-CG50** built with **fxSDK + gint** using the same embedded 12×16 Arabic bitmap font and BiDi shaping engine verified in [arnotes](https://github.com/hsd760941-jpg/arnotes).

## Included Formulas (21 Entries, Chapters ف1–ف9)

| # | الفصل | القانون | المعادلة |
|---|---|---|---|
| 1 | ف1 | الضغط | `P = F / A` |
| 2 | ف1 | قانون بويل | `P1 * V1 = P2 * V2` |
| 3 | ف1 | مبدأ باسكال | `F1 / A1 = F2 / A2` |
| 4 | ف1 | قوة الطفو | `Fb = W_air - W_water` |
| 5 | ف2 | قانون هوك | `F = k * x` |
| 6 | ف2 | الزمن الدوري للموجة | `T = lambda / v` |
| 7 | ف3 | مسافة الصدى | `d = (v * t) / 2` |
| 8 | ف3 | سرعة الموجة | `v = lambda * f` |
| 9 | ف3 | دوبلر (اقتراب) | `fd = fs * v / (v - vs)` |
| 10 | ف3 | الرنين المفتوح | `fn = n * f1` |
| 11 | ف4 | الاستضاءة | `E = P / (4 * pi * r^2)` |
| 12 | ف5 | البعد البؤري للمرآة | `f = r / 2` |
| 13 | ف5-6 | المرايا والعدسات | `1/f = 1/do + 1/di` |
| 14 | ف6 | التكبير | `hi / ho = -di / do` |
| 15 | ف6 | معامل الانكسار | `n = (3e8) / v` |
| 16 | ف7 | شقي يونغ | `lambda = (x * d) / L` |
| 17 | ف8 | تكمية الشحنة | `q = n * 1.6e-19` |
| 18 | ف8 | قانون كولوم | `F = 9e9 * q1 * q2 / (r^2)` |
| 19 | ف9 | شدة المجال الكهربائي | `E = F / q` |
| 20 | ف9 | الشغل والجهد | `W = q * V` |
| 21 | ف9 | سعة المكثف | `C = q / V` |

Every formula solves analytically for **any single unknown variable** left empty (`?`).

## Controls

### Main Menu
- `UP` / `DOWN`: Move selection
- `F1` / `F2`: Page up / Page down
- `EXE` / `F6`: Open selected formula
- `EXIT`: Exit add-in

### Solver Screen
- `0–9`, `.`: Enter digits and decimal point
- `(-)` / `-` / `F2`: Toggle negative sign (or enter negative exponent after `E`)
- `×10^x` (`KEY_EXP`) / `F3`: Enter scientific notation `E` (e.g. `1.6E-19`, `3E8`)
- `DEL`: Backspace
- `AC/ON`: Clear current field
- `F1`: Clear all fields
- `UP` / `DOWN`: Switch variable row
- `F6` or `EXE`: Solve analytically for the single empty (`?`) variable
- `EXIT` / `F5`: Return to menu

## Installing on fx-CG50
Copy **`PHYSOLV.g3a`** to the root of your calculator's USB Flash drive (`\fls0\`), safely eject, and launch **PHYSOLV** from the Main Menu.
