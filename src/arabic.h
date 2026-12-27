#ifndef ARNOTES_ARABIC_H
#define ARNOTES_ARABIC_H

#include <stddef.h>
#include <stdint.h>

/*
 * Shape a logical UTF-8 slice into Presentation Forms-B / ASCII / digits.
 * Handles isolated/final/initial/medial forms, Lam-Alef ligatures,
 * and diacritic-transparent joining.
 * Returns number of shaped codepoints written to out_glyphs (<= max_glyphs).
 */
int ar_shape_line(const char *utf8, size_t len, uint16_t *out_glyphs, int max_glyphs);

/* Returns 1 if the UTF-8 slice contains any Arabic strong characters. */
int ar_has_rtl(const char *utf8, size_t len);

/*
 * Reorder a shaped glyph buffer into visual left-to-right drawing order.
 * Returns 1 if the line base direction is RTL, 0 if LTR.
 * dir_mode: 0 = auto, 1 = force LTR, 2 = force RTL (for wrapped continuations).
 */
int ar_reorder_visual(uint16_t *glyphs, int count, int force_ltr);

/*
 * Measure the pixel width of a logical UTF-8 slice after shaping.
 */
int ar_measure_utf8(const char *utf8, size_t len);

/*
 * Find how many bytes from utf8[0..len-1] fit within max_px pixels after shaping.
 * Prefers breaking on ASCII space boundaries; falls back to a UTF-8 character boundary
 * if a single word is wider than max_px. Always consumes at least one character if len > 0.
 */
size_t ar_find_wrap_len(const char *utf8, size_t len, int max_px);

#endif /* ARNOTES_ARABIC_H */
