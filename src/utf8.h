#ifndef ARNOTES_UTF8_H
#define ARNOTES_UTF8_H

#include <stddef.h>
#include <stdint.h>

/* Decode one UTF-8 codepoint from s[0..len-1]. Returns bytes consumed (>=1) or 0 if len==0. */
size_t utf8_decode(const char *s, size_t len, uint32_t *cp);

/* Character classification helpers for Arabic shaping and BiDi */
int is_arabic_diacritic(uint32_t cp);
int is_arabic_letter(uint32_t cp);
int is_arabic_pfb(uint32_t cp);
int is_arabic_strong(uint32_t cp);
int is_ltr_strong(uint32_t cp);
int is_digit_cp(uint32_t cp);

#endif /* ARNOTES_UTF8_H */
