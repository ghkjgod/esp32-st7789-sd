#ifndef MINI_FONT_H
#define MINI_FONT_H

#include <stdint.h>
#include "st7789.h"

/** Draw upper-case 5x7 text. Lower-case input is converted to upper-case. */
void mini_font_draw_text(TFT_t *tft, int16_t x, int16_t y,
                         const char *text, uint16_t color, uint8_t scale);

/** Return the pixel width of a string at the requested scale. */
int16_t mini_font_text_width(const char *text, uint8_t scale);

#endif
