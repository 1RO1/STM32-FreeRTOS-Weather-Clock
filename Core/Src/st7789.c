#include "st7789.h"

static void ST7789_Select(void)
{
}

static void ST7789_Deselect(void)
{
}

static void ST7789_SendByte(uint8_t b)
{
    uint8_t i;
    for (i = 0; i < 8; i++) {
        HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_SCK_PIN, GPIO_PIN_RESET);
        if (b & 0x80) {
            HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_MOSI_PIN, GPIO_PIN_SET);
        } else {
            HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_MOSI_PIN, GPIO_PIN_RESET);
        }
        HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_SCK_PIN, GPIO_PIN_SET);
        b <<= 1;
    }
}

static void ST7789_StartCmd(uint8_t cmd)
{
    ST7789_Select();
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_DC_PIN, GPIO_PIN_RESET);
    ST7789_SendByte(cmd);
}

static void ST7789_SendData(const uint8_t *d, uint16_t len)
{
    uint16_t i;
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_DC_PIN, GPIO_PIN_SET);
    for (i = 0; i < len; i++) {
        ST7789_SendByte(d[i]);
    }
}

static void ST7789_WriteCmd(uint8_t cmd)
{
    ST7789_StartCmd(cmd);
    ST7789_Deselect();
}

static void ST7789_WriteCmdData(uint8_t cmd, const uint8_t *d, uint16_t len)
{
    ST7789_StartCmd(cmd);
    if (len) {
        ST7789_SendData(d, len);
    }
    ST7789_Deselect();
}

static void ST7789_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint8_t d[4];
    d[0] = (uint8_t)(x0 >> 8); d[1] = (uint8_t)x0;
    d[2] = (uint8_t)(x1 >> 8); d[3] = (uint8_t)x1;
    ST7789_StartCmd(0x2A);
    ST7789_SendData(d, 4);

    d[0] = (uint8_t)(y0 >> 8); d[1] = (uint8_t)y0;
    d[2] = (uint8_t)(y1 >> 8); d[3] = (uint8_t)y1;
    ST7789_StartCmd(0x2B);
    ST7789_SendData(d, 4);

    ST7789_StartCmd(0x2C);
}

void ST7789_Init(void)
{
    GPIO_InitTypeDef g = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_AFIO_CLK_ENABLE();

    g.Pin   = LCD_DC_PIN | LCD_RST_PIN | LCD_BLK_PIN | LCD_SCK_PIN | LCD_MOSI_PIN;
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    g.Pull  = GPIO_NOPULL;
    HAL_GPIO_Init(LCD_GPIO_PORT, &g);

    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_BLK_PIN,  GPIO_PIN_SET);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_RST_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_DC_PIN,  GPIO_PIN_SET);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_SCK_PIN, GPIO_PIN_SET);

    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_RST_PIN, GPIO_PIN_RESET);
    HAL_Delay(20);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_RST_PIN, GPIO_PIN_SET);
    HAL_Delay(50);

    {
        static const uint8_t seq_pwr[] = {
            0x0C,0x0C,0x00,0x33,0x33
        };
        static const uint8_t seq_pw1[] = {
            0xA4,0xA1
        };
        static const uint8_t seq_gam1[] = {
            0xD0,0x04,0x0D,0x11,0x13,0x2B,0x3F,0x54,0x4C,0x18,0x0D,0x0B,0x1F,0x23
        };
        static const uint8_t seq_gam2[] = {
            0xD0,0x04,0x0C,0x11,0x13,0x2C,0x3F,0x44,0x51,0x2F,0x1F,0x1F,0x20,0x23
        };
        uint8_t d;

        d = 0x00;  ST7789_WriteCmdData(0x36, &d, 1);
        d = 0x05;  ST7789_WriteCmdData(0x3A, &d, 1);
        ST7789_WriteCmdData(0xB2, seq_pwr, sizeof(seq_pwr));
        d = 0x35; ST7789_WriteCmdData(0xB7, &d, 1);
        d = 0x19; ST7789_WriteCmdData(0xBB, &d, 1);
        d = 0x2C; ST7789_WriteCmdData(0xC0, &d, 1);
        d = 0x01; ST7789_WriteCmdData(0xC2, &d, 1);
        d = 0x12; ST7789_WriteCmdData(0xC3, &d, 1);
        d = 0x20; ST7789_WriteCmdData(0xC4, &d, 1);
        d = 0x0F; ST7789_WriteCmdData(0xC6, &d, 1);
        ST7789_WriteCmdData(0xD0, seq_pw1, sizeof(seq_pw1));
        ST7789_WriteCmdData(0xE0, seq_gam1, sizeof(seq_gam1));
        ST7789_WriteCmdData(0xE1, seq_gam2, sizeof(seq_gam2));
    }
    ST7789_WriteCmd(0x21);
    ST7789_WriteCmd(0x11);
    HAL_Delay(120);
    ST7789_WriteCmd(0x29);
    HAL_Delay(20);

    ST7789_SetRotation(0);
    ST7789_Fill(ST7789_BLACK);
}

void ST7789_Backlight(uint8_t on)
{
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_BLK_PIN, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void ST7789_SetRotation(uint8_t m)
{
    static const uint8_t madctl[] = { 0x00, 0x60, 0xC0, 0xA0 };
    uint8_t d = madctl[m & 3];
    ST7789_WriteCmdData(0x36, &d, 1);
}

uint16_t ST7789_Color888(uint8_t r, uint8_t g, uint8_t b)
{
    return (uint16_t)(((r & 0xF8u) << 8) | ((g & 0xFCu) << 3) | (b >> 3));
}

void ST7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    uint32_t n = (uint32_t)w * h;
    uint32_t i;

    if (w == 0 || h == 0) {
        return;
    }
    ST7789_SetWindow(x, y, (uint16_t)(x + w - 1), (uint16_t)(y + h - 1));
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_DC_PIN, GPIO_PIN_SET);

    for (i = 0; i < n; i++) {
        ST7789_SendByte((uint8_t)(color >> 8));
        ST7789_SendByte((uint8_t)(color & 0xFF));
    }
    ST7789_Deselect();
}

void ST7789_Fill(uint16_t color)
{
    ST7789_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, color);
}

void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
    ST7789_SetWindow(x, y, x, y);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_DC_PIN, GPIO_PIN_SET);
    ST7789_SendByte((uint8_t)(color >> 8));
    ST7789_SendByte((uint8_t)(color & 0xFF));
    ST7789_Deselect();
}

static int16_t ST7789_ISqrt(int32_t n)
{
    int32_t x = n, y = 0;
    for (int32_t b = 0x40000000; b > 0; b >>= 1) {
        if (x >= y + b) {
            x -= y + b;
            y = (y >> 1) + b;
        } else {
            y >>= 1;
        }
    }
    return (int16_t)y;
}

void ST7789_FillCircle(int16_t cx, int16_t cy, int16_t r, uint16_t color)
{
    int16_t y;
    int32_t rr = (int32_t)r * r;
    for (y = -r; y <= r; y++) {
        int16_t dx = ST7789_ISqrt(rr - (int32_t)y * y);
        int16_t x1 = cx - dx;
        int16_t x2 = cx + dx;
        if (x1 < 0) { x1 = 0; }
        if (x2 > (int16_t)(LCD_WIDTH - 1)) { x2 = (int16_t)(LCD_WIDTH - 1); }
        if ((cy + y) >= 0 && (cy + y) < (int16_t)LCD_HEIGHT) {
            ST7789_FillRect((uint16_t)x1, (uint16_t)(cy + y), (uint16_t)(x2 - x1 + 1), 1, color);
        }
    }
}

void ST7789_FillRoundRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t r, uint16_t color)
{
    if (r > w / 2) { r = w / 2; }
    if (r > h / 2) { r = h / 2; }
    if (r < 1) {
        ST7789_FillRect(x, y, w, h, color);
        return;
    }

    ST7789_FillRect((uint16_t)(x + r), y, (uint16_t)(w - 2 * r), h, color);
    ST7789_FillRect(x, (uint16_t)(y + r), r, (uint16_t)(h - 2 * r), color);
    ST7789_FillRect((uint16_t)(x + w - r), (uint16_t)(y + r), r, (uint16_t)(h - 2 * r), color);
    ST7789_FillCircle((int16_t)(x + r), (int16_t)(y + r), (int16_t)r, color);
    ST7789_FillCircle((int16_t)(x + w - r - 1), (int16_t)(y + r), (int16_t)r, color);
    ST7789_FillCircle((int16_t)(x + r), (int16_t)(y + h - r - 1), (int16_t)r, color);
    ST7789_FillCircle((int16_t)(x + w - r - 1), (int16_t)(y + h - r - 1), (int16_t)r, color);
}

uint16_t ST7789_TextWidth(const char *s, uint8_t scale)
{
    uint16_t w = 0;
    while (*s) {
        uint8_t b0 = (uint8_t)*s;
        if (b0 < 0x80) {
            w += ASCII_CHAR_W * scale;
            s++;
        } else if ((b0 & 0xF0) == 0xE0) {
            w += CN_CHAR_W * scale;
            s += 3;
        } else {
            s++;
        }
    }
    return w;
}

static void ST7789_DrawAsciiChar(uint16_t x, uint16_t y, uint8_t c, uint16_t fg, uint8_t scale)
{
    const uint8_t *bmp = Font_GetASCII(c);
    int r, b;
    for (r = 0; r < ASCII_CHAR_H; r++) {
        for (b = 0; b < ASCII_CHAR_W; b++) {
            if (bmp[r] & (0x80u >> b)) {
                ST7789_FillRect((uint16_t)(x + b * scale), (uint16_t)(y + r * scale),
                                scale, scale, fg);
            }
        }
    }
}

static void ST7789_DrawCNChar(uint16_t x, uint16_t y, uint32_t cp, uint16_t fg, uint8_t scale)
{
    const uint8_t *bmp = Font_GetCN(cp);
    int r, b;
    for (r = 0; r < CN_CHAR_H; r++) {
        for (b = 0; b < CN_CHAR_W; b++) {
            if (bmp == NULL) {

                int edge = (r == 0 || r == CN_CHAR_H - 1 || b == 0 || b == CN_CHAR_W - 1);
                if (edge) {
                    ST7789_FillRect((uint16_t)(x + b * scale), (uint16_t)(y + r * scale),
                                    scale, scale, fg);
                }
                continue;
            }
            if (bmp[2 * r + (b / 8)] & (0x80u >> (b % 8))) {
                ST7789_FillRect((uint16_t)(x + b * scale), (uint16_t)(y + r * scale),
                                scale, scale, fg);
            }
        }
    }
}

void ST7789_DrawText(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint8_t scale)
{
    uint16_t cx = x;
    while (*s) {
        uint8_t b0 = (uint8_t)*s;
        if (b0 < 0x80) {
            ST7789_DrawAsciiChar(cx, y, b0, fg, scale);
            cx = (uint16_t)(cx + ASCII_CHAR_W * scale);
            s++;
        } else if ((b0 & 0xF0) == 0xE0) {

            uint32_t cp = ((uint32_t)(b0 & 0x0Fu) << 12)
                        | ((uint32_t)((uint8_t)s[1] & 0x3Fu) << 6)
                        | ((uint32_t)((uint8_t)s[2] & 0x3Fu));
            ST7789_DrawCNChar(cx, y, cp, fg, scale);
            cx = (uint16_t)(cx + CN_CHAR_W * scale);
            s += 3;
        } else if ((b0 & 0xE0) == 0xC0) {
            s += 2;
        } else {
            s++;
        }
    }
}

void ST7789_DrawTextLarge(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint8_t scale)
{
    uint16_t cx = x;
    while (*s) {
        uint8_t b0 = (uint8_t)*s;
        if (b0 < 0x80) {

            const uint8_t *bmp = Font_GetASCII_Large(b0);
            int r, b;
            for (r = 0; r < ASCII_LARGE_H; r++) {
                for (b = 0; b < ASCII_LARGE_W; b++) {
                    if (bmp[2 * r + (b / 8)] & (0x80u >> (b % 8))) {
                        ST7789_FillRect((uint16_t)(cx + b * scale), (uint16_t)(y + r * scale),
                                        scale, scale, fg);
                    }
                }
            }
            cx = (uint16_t)(cx + ASCII_LARGE_W * scale);
            s++;
        } else if ((b0 & 0xF0) == 0xE0) {

            uint32_t cp = ((uint32_t)(b0 & 0x0Fu) << 12)
                        | ((uint32_t)((uint8_t)s[1] & 0x3Fu) << 6)
                        | ((uint32_t)((uint8_t)s[2] & 0x3Fu));
            ST7789_DrawCNChar(cx, y, cp, fg, 1);
            cx = (uint16_t)(cx + CN_CHAR_W);
            s += 3;
        } else if ((b0 & 0xE0) == 0xC0) {
            s += 2;
        } else {
            s++;
        }
    }
}

void ST7789_DrawTextMid(uint16_t x, uint16_t y, const char *s, uint16_t fg)
{
    uint16_t cx = x;
    while (*s) {
        uint8_t b0 = (uint8_t)*s;
        if (b0 < 0x80) {
            const uint8_t *bmp = Font_GetASCII_Mid(b0);
            int r, b;
            for (r = 0; r < ASCII_MID_H; r++) {
                for (b = 0; b < ASCII_MID_W; b++) {
                    if (bmp[2 * r + (b / 8)] & (0x80u >> (b % 8))) {
                        ST7789_FillRect((uint16_t)(cx + b), (uint16_t)(y + r), 1, 1, fg);
                    }
                }
            }
            cx = (uint16_t)(cx + ASCII_MID_W);
            s++;
        } else if ((b0 & 0xF0) == 0xE0) {
            uint32_t cp = ((uint32_t)(b0 & 0x0Fu) << 12)
                        | ((uint32_t)((uint8_t)s[1] & 0x3Fu) << 6)
                        | ((uint32_t)((uint8_t)s[2] & 0x3Fu));
            const uint8_t *bmp = Font_GetCN_Mid(cp);
            int r, b;
            for (r = 0; r < CN_MID_H; r++) {
                for (b = 0; b < CN_MID_W; b++) {
                    if (bmp == NULL) {

                        int edge = (r == 0 || r == CN_MID_H - 1 || b == 0 || b == CN_MID_W - 1);
                        if (edge) {
                            ST7789_FillRect((uint16_t)(cx + b), (uint16_t)(y + r), 1, 1, fg);
                        }
                        continue;
                    }
                    if (bmp[3 * r + (b / 8)] & (0x80u >> (b % 8))) {
                        ST7789_FillRect((uint16_t)(cx + b), (uint16_t)(y + r), 1, 1, fg);
                    }
                }
            }
            cx = (uint16_t)(cx + CN_MID_W);
            s += 3;
        } else if ((b0 & 0xE0) == 0xC0) {
            s += 2;
        } else {
            s++;
        }
    }
}

uint16_t ST7789_TextWidthMid(const char *s)
{
    uint16_t w = 0;
    while (*s) {
        uint8_t b0 = (uint8_t)*s;
        if (b0 < 0x80) {
            w += ASCII_MID_W;
            s++;
        } else if ((b0 & 0xF0) == 0xE0) {
            w += CN_MID_W;
            s += 3;
        } else {
            s++;
        }
    }
    return w;
}

void ST7789_ShowImage(uint16_t x0, uint16_t y0, uint16_t w, uint16_t h, const uint8_t *img)
{
    uint32_t total_pixels = (uint32_t)w * h;
    uint32_t i;

    ST7789_SetWindow(x0, y0, (uint16_t)(x0 + w - 1), (uint16_t)(y0 + h - 1));

    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_DC_PIN, GPIO_PIN_SET);

    for (i = 0; i < total_pixels; i++) {
        ST7789_SendByte(img[i * 2]);
        ST7789_SendByte(img[i * 2 + 1]);
    }

    ST7789_Deselect();
}
