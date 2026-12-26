#ifndef __FONT_H
#define __FONT_H

#include <stdint.h>
#include <stddef.h>

#define ASCII_CHAR_W 8
#define ASCII_CHAR_H 16
#define CN_CHAR_W    16
#define CN_CHAR_H    16
#define ASCII_LARGE_W 16
#define ASCII_LARGE_H 32
#define ASCII_MID_W   12
#define ASCII_MID_H   24
#define CN_MID_W      24
#define CN_MID_H      24

const uint8_t *Font_GetASCII(uint8_t c);

const uint8_t *Font_GetASCII_Large(uint8_t c);

const uint8_t *Font_GetASCII_Mid(uint8_t c);

const uint8_t *Font_GetCN(uint32_t codepoint);

const uint8_t *Font_GetCN_Mid(uint32_t codepoint);

#endif
