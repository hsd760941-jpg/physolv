#include "utf8.h"

size_t utf8_decode(const char *s, size_t len, uint32_t *cp)
{
    if (len == 0) {
        *cp = 0;
        return 0;
    }

    uint8_t b0 = (uint8_t)s[0];
    if (b0 < 0x80) {
        *cp = b0;
        return 1;
    }
    if ((b0 & 0xE0) == 0xC0) {
        if (len >= 2 && ((uint8_t)s[1] & 0xC0) == 0x80) {
            uint32_t v = ((uint32_t)(b0 & 0x1F) << 6) |
                         (uint32_t)((uint8_t)s[1] & 0x3F);
            if (v >= 0x80) {
                *cp = v;
                return 2;
            }
        }
        *cp = 0xFFFD;
        return 1;
    }
    if ((b0 & 0xF0) == 0xE0) {
        if (len >= 3 &&
            ((uint8_t)s[1] & 0xC0) == 0x80 &&
            ((uint8_t)s[2] & 0xC0) == 0x80) {
            uint32_t v = ((uint32_t)(b0 & 0x0F) << 12) |
                         ((uint32_t)((uint8_t)s[1] & 0x3F) << 6) |
                         (uint32_t)((uint8_t)s[2] & 0x3F);
            if (v >= 0x800) {
                *cp = v;
                return 3;
            }
        }
        *cp = 0xFFFD;
        return 1;
    }
    if ((b0 & 0xF8) == 0xF0) {
        if (len >= 4 &&
            ((uint8_t)s[1] & 0xC0) == 0x80 &&
            ((uint8_t)s[2] & 0xC0) == 0x80 &&
            ((uint8_t)s[3] & 0xC0) == 0x80) {
            uint32_t v = ((uint32_t)(b0 & 0x07) << 18) |
                         ((uint32_t)((uint8_t)s[1] & 0x3F) << 12) |
                         ((uint32_t)((uint8_t)s[2] & 0x3F) << 6) |
                         (uint32_t)((uint8_t)s[3] & 0x3F);
            if (v >= 0x10000 && v <= 0x10FFFF) {
                *cp = v;
                return 4;
            }
        }
        *cp = 0xFFFD;
        return 1;
    }

    *cp = 0xFFFD;
    return 1;
}

int is_arabic_diacritic(uint32_t cp)
{
    if (cp >= 0x0610 && cp <= 0x061A) return 1;
    if (cp >= 0x064B && cp <= 0x065F) return 1;
    if (cp == 0x0670) return 1;
    if (cp >= 0x06D6 && cp <= 0x06ED) return 1;
    /* Invisible bidi controls / ZWNJ / ZWJ / BOM */
    if (cp == 0x200E || cp == 0x200F || cp == 0xFEFF) return 1;
    return 0;
}

int is_arabic_letter(uint32_t cp)
{
    return (cp >= 0x0621 && cp <= 0x064A) || cp == 0x0671;
}

int is_arabic_pfb(uint32_t cp)
{
    return (cp >= 0xFE70 && cp <= 0xFEFE);
}

int is_arabic_strong(uint32_t cp)
{
    if (is_arabic_letter(cp)) return 1;
    if (is_arabic_pfb(cp)) return 1;
    if (cp == 0x060C || cp == 0x061B || cp == 0x061F) return 1;
    return 0;
}

int is_ltr_strong(uint32_t cp)
{
    if ((cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z')) return 1;
    if (cp >= 0x00C0 && cp <= 0x024F) return 1;
    return 0;
}

int is_digit_cp(uint32_t cp)
{
    if (cp >= '0' && cp <= '9') return 1;
    if (cp >= 0x0660 && cp <= 0x0669) return 1;
    return 0;
}
