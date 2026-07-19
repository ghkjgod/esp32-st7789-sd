#include "mini_font.h"

#include <ctype.h>
#include <stddef.h>
#include <string.h>

#include "hardware_config.h"

/* Five columns per glyph, least-significant bit at the top. */
static const uint8_t s_digits[10][5] = {
    {0x3e, 0x51, 0x49, 0x45, 0x3e},
    {0x00, 0x42, 0x7f, 0x40, 0x00},
    {0x42, 0x61, 0x51, 0x49, 0x46},
    {0x21, 0x41, 0x45, 0x4b, 0x31},
    {0x18, 0x14, 0x12, 0x7f, 0x10},
    {0x27, 0x45, 0x45, 0x45, 0x39},
    {0x3c, 0x4a, 0x49, 0x49, 0x30},
    {0x01, 0x71, 0x09, 0x05, 0x03},
    {0x36, 0x49, 0x49, 0x49, 0x36},
    {0x06, 0x49, 0x49, 0x29, 0x1e},
};

static const uint8_t s_letters[26][5] = {
    {0x7e, 0x11, 0x11, 0x11, 0x7e}, /* A */
    {0x7f, 0x49, 0x49, 0x49, 0x36}, /* B */
    {0x3e, 0x41, 0x41, 0x41, 0x22}, /* C */
    {0x7f, 0x41, 0x41, 0x22, 0x1c}, /* D */
    {0x7f, 0x49, 0x49, 0x49, 0x41}, /* E */
    {0x7f, 0x09, 0x09, 0x09, 0x01}, /* F */
    {0x3e, 0x41, 0x49, 0x49, 0x7a}, /* G */
    {0x7f, 0x08, 0x08, 0x08, 0x7f}, /* H */
    {0x00, 0x41, 0x7f, 0x41, 0x00}, /* I */
    {0x20, 0x40, 0x41, 0x3f, 0x01}, /* J */
    {0x7f, 0x08, 0x14, 0x22, 0x41}, /* K */
    {0x7f, 0x40, 0x40, 0x40, 0x40}, /* L */
    {0x7f, 0x02, 0x0c, 0x02, 0x7f}, /* M */
    {0x7f, 0x04, 0x08, 0x10, 0x7f}, /* N */
    {0x3e, 0x41, 0x41, 0x41, 0x3e}, /* O */
    {0x7f, 0x09, 0x09, 0x09, 0x06}, /* P */
    {0x3e, 0x41, 0x51, 0x21, 0x5e}, /* Q */
    {0x7f, 0x09, 0x19, 0x29, 0x46}, /* R */
    {0x46, 0x49, 0x49, 0x49, 0x31}, /* S */
    {0x01, 0x01, 0x7f, 0x01, 0x01}, /* T */
    {0x3f, 0x40, 0x40, 0x40, 0x3f}, /* U */
    {0x1f, 0x20, 0x40, 0x20, 0x1f}, /* V */
    {0x3f, 0x40, 0x38, 0x40, 0x3f}, /* W */
    {0x63, 0x14, 0x08, 0x14, 0x63}, /* X */
    {0x07, 0x08, 0x70, 0x08, 0x07}, /* Y */
    {0x61, 0x51, 0x49, 0x45, 0x43}, /* Z */
};

static void glyph_for(char character, uint8_t glyph[5])
{
    memset(glyph, 0, 5);
    unsigned char ch = (unsigned char)character;
    if (ch >= 'a' && ch <= 'z') {
        ch = (unsigned char)toupper(ch);
    }

    if (ch >= '0' && ch <= '9') {
        memcpy(glyph, s_digits[ch - '0'], 5);
        return;
    }
    if (ch >= 'A' && ch <= 'Z') {
        memcpy(glyph, s_letters[ch - 'A'], 5);
        return;
    }

    static const uint8_t dash[5]     = {0x08, 0x08, 0x08, 0x08, 0x08};
    static const uint8_t dot[5]      = {0x00, 0x60, 0x60, 0x00, 0x00};
    static const uint8_t colon[5]    = {0x00, 0x36, 0x36, 0x00, 0x00};
    static const uint8_t slash[5]    = {0x20, 0x10, 0x08, 0x04, 0x02};
    static const uint8_t underscore[5] = {0x40, 0x40, 0x40, 0x40, 0x40};
    static const uint8_t question[5] = {0x02, 0x01, 0x51, 0x09, 0x06};
    static const uint8_t bang[5]     = {0x00, 0x00, 0x5f, 0x00, 0x00};
    static const uint8_t hash[5]     = {0x14, 0x7f, 0x14, 0x7f, 0x14};
    static const uint8_t pipe[5]     = {0x00, 0x00, 0x7f, 0x00, 0x00};

    const uint8_t *source = NULL;
    switch (ch) {
    case ' ': return;
    case '-': source = dash; break;
    case '.': source = dot; break;
    case ':': source = colon; break;
    case '/': source = slash; break;
    case '_': source = underscore; break;
    case '?': source = question; break;
    case '!': source = bang; break;
    case '#': source = hash; break;
    case '|': source = pipe; break;
    default: source = question; break;
    }
    memcpy(glyph, source, 5);
}

void mini_font_draw_text(TFT_t *tft, int16_t x, int16_t y,
                         const char *text, uint16_t color, uint8_t scale)
{
    if (tft == NULL || text == NULL || scale == 0) {
        return;
    }

    for (size_t index = 0; text[index] != '\0'; ++index) {
        uint8_t glyph[5];
        glyph_for(text[index], glyph);
        for (int column = 0; column < 5; ++column) {
            for (int row = 0; row < 7; ++row) {
                if ((glyph[column] & (1U << row)) == 0) {
                    continue;
                }
                int16_t x1 = x + column * scale;
                int16_t y1 = y + row * scale;
                if (x1 >= TFT_WIDTH || y1 >= TFT_HEIGHT ||
                    x1 + scale <= 0 || y1 + scale <= 0) {
                    continue;
                }
                lcdDrawFillRect(tft,
                                (uint16_t)(x1 < 0 ? 0 : x1),
                                (uint16_t)(y1 < 0 ? 0 : y1),
                                (uint16_t)(x1 + scale - 1),
                                (uint16_t)(y1 + scale - 1),
                                color);
            }
        }
        x += 6 * scale;
        if (x >= TFT_WIDTH) {
            break;
        }
    }
}

int16_t mini_font_text_width(const char *text, uint8_t scale)
{
    if (text == NULL || scale == 0) {
        return 0;
    }
    size_t length = strlen(text);
    return length == 0 ? 0 : (int16_t)((length * 6 - 1) * scale);
}
