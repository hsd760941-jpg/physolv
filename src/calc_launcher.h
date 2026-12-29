#ifndef CALC_LAUNCHER_H
#define CALC_LAUNCHER_H

/* Configurable launch code to unlock the main add-in mode. */
#ifndef LAUNCH_CODE
#define LAUNCH_CODE "07"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Run the Casio ClassWiz-style monochrome LCD calculator launcher.
 * - Background: #DCE2DC (RGB565 0xDF1B)
 * - Primary text & borders: #111611 (RGB565 0x10A2)
 * - Grid lines: #8A948A (RGB565 0x8CA1)
 * - Typing LAUNCH_CODE and pressing EXE clears the screen and returns 1
 *   to hand full control back to the original add-in UI untouched.
 * - Pressing EXIT on the launcher screen returns 0 so main() exits cleanly.
 */
int calc_launcher_run(void);

#ifdef __cplusplus
}
#endif

#endif /* CALC_LAUNCHER_H */
