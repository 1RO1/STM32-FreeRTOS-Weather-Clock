#ifndef __ST7789_H
#define __ST7789_H

#include "global.h"
#include "font.h"

#define LCD_WIDTH   240
#define LCD_HEIGHT  240

#define ST7789_WHITE    0xFFFF
#define ST7789_BLACK    0x0000
#define ST7789_RED      0xF800
#define ST7789_GREEN    0x07E0
#define ST7789_BLUE     0x001F
#define ST7789_YELLOW   0xFFE0
#define ST7789_CYAN     0x07FF
#define ST7789_MAGENTA  0xF81F
#define ST7789_ORANGE   0xFD20
#define ST7789_GRAY     0x8410

void ST7789_Init(void);

void ST7789_SetRotation(uint8_t m);

void ST7789_Backlight(uint8_t on);

void ST7789_Fill(uint16_t color);

void ST7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color);

void ST7789_FillCircle(int16_t cx, int16_t cy, int16_t r, uint16_t color);

void ST7789_FillRoundRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t r, uint16_t color);

uint16_t ST7789_TextWidth(const char *s, uint8_t scale);

void ST7789_DrawText(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint8_t scale);

void ST7789_DrawTextLarge(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint8_t scale);

void ST7789_DrawTextMid(uint16_t x, uint16_t y, const char *s, uint16_t fg);

uint16_t ST7789_TextWidthMid(const char *s);

uint16_t ST7789_Color888(uint8_t r, uint8_t g, uint8_t b);

void ST7789_ShowImage(uint16_t x0, uint16_t y0, uint16_t w, uint16_t h, const uint8_t *img);

#endif
