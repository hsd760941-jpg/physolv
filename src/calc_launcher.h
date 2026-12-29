#ifndef CALC_LAUNCHER_H
#define CALC_LAUNCHER_H

#include <gint/keyboard.h>

/* Configurable launch code to unlock the main add-in mode. */
#ifndef LAUNCH_CODE
#define LAUNCH_CODE "07"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Run the Casio fx-991ES PLUS monochrome dot-matrix LCD calculator launcher.
 * - Default muted LCD: background #8A9082 (0x8C90), foreground #1E211B (0x1903)
 * - VARS warm dim mode: background #1A1612 (0x18A2), foreground #4D4339 (0x4A27)
 * - Typing LAUNCH_CODE and pressing EXE unlocks the app (returns 1).
 * - Pressing EXIT on the launcher screen returns 0 so main() exits cleanly.
 * - Intercepts SHIFT+AC/ON (resets state, draws clean calc screen, powers off)
 *   and MENU (resets state, draws clean calc screen, opens OS main menu).
 */
int calc_launcher_run(void);

/*
 * Unified global input poller for all screens across all 5 apps.
 * Intercepts:
 * - SHIFT + AC/ON : full session reset, clean calc screen, power off -> returns -1
 * - MENU          : full session reset, clean calc screen, OS menu   -> returns -1
 * - Double AC/ON  : full session reset back to calc launcher         -> returns -1
 * - X,θ,T         : debounced non-recursive switch to calc overlay   -> returns  0
 * - OPTN          : debounced EN <-> AR language toggle              -> returns  0
 * - VARS          : debounced dark <-> warm low-contrast theme       -> returns  0
 * Returns:
 *   1 = normal key event written to *ev_out
 *   0 = global toggle / quick-switch completed (caller should redraw in-place)
 *  -1 = session reset requested (caller must unwind back to main() loop)
 */
int app_getkey(key_event_t *ev_out);

/* 0 = English (default on every app open), 1 = Arabic. */
int app_is_arabic(void);

/* 0 = standard dark UI, 1 = warm low-contrast reading theme. */
int app_is_warm_theme(void);

/* 1 if unlocked into the main app workspace, 0 if on calc launcher. */
int app_is_unlocked(void);

/* 1 if a session reset was requested and not yet cleared by main(). */
int app_reset_requested(void);

/* Clear pending reset flag after returning to calc_launcher_run(). */
void app_clear_reset(void);

/* Debounce helper: waits until the given key is physically released. */
void app_wait_key_release(int key);

#ifdef __cplusplus
}
#endif

#endif /* CALC_LAUNCHER_H */
