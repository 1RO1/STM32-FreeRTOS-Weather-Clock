#ifndef __UI_H
#define __UI_H

#include <stdint.h>
#include "st7789.h"

typedef enum {
    UI_ICON_SUN = 0,
    UI_ICON_CLOUD,
    UI_ICON_RAIN,
    UI_ICON_MOON,
    UI_ICON_THERMO
} UiIcon_t;

#define UI_TEXT_SMALL   0
#define UI_TEXT_LARGE   1

void ui_draw_card(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

void ui_text(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint8_t size);

void ui_draw_weather_icon(uint16_t x, uint16_t y, UiIcon_t type, uint16_t bg, uint8_t scale);

UiIcon_t ui_icon_from_weather(const char *desc, uint8_t hour);

extern	 const	uint8_t gImage_ro[115200] ;
#endif
