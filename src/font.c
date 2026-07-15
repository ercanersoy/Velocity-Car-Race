// font.c - Procedural 5x7 bitmap font source file of this application
//
// Copyright (c) 2026 Ercan Ersoy
// This file licensed under the MIT License.
// Written by Ercan Ersoy helped by Anthropic Claude Fable 5.
#include "velocity.h"

#define FONT_TEX_W 64
#define FONT_TEX_H 64
#define CELL_W 6
#define CELL_H 8
#define GRID_COLS (FONT_TEX_W / CELL_W)   /* 10 */

typedef struct {
    unsigned short cp;
    const char *px;     /* 7 rows x 5 cols, 'X' = pixel set */
} Glyph;

static const Glyph glyphs[] = {
    { ' ',  "....." "....." "....." "....." "....." "....." "....." },
    { '!',  "..X.." "..X.." "..X.." "..X.." "..X.." "....." "..X.." },
    { '"',  ".X.X." ".X.X." "....." "....." "....." "....." "....." },
    { '\'', "..X.." "..X.." "....." "....." "....." "....." "....." },
    { '(',  "...X." "..X.." ".X..." ".X..." ".X..." "..X.." "...X." },
    { ')',  ".X..." "..X.." "...X." "...X." "...X." "..X.." ".X..." },
    { '+',  "....." "..X.." "..X.." "XXXXX" "..X.." "..X.." "....." },
    { ',',  "....." "....." "....." "....." "....." "..XX." "..X.." },
    { '-',  "....." "....." "....." "XXXXX" "....." "....." "....." },
    { '.',  "....." "....." "....." "....." "....." "..XX." "..XX." },
    { '/',  "....X" "...X." "...X." "..X.." ".X..." ".X..." "X...." },
    { '0',  ".XXX." "X...X" "X..XX" "X.X.X" "XX..X" "X...X" ".XXX." },
    { '1',  "..X.." ".XX.." "..X.." "..X.." "..X.." "..X.." ".XXX." },
    { '2',  ".XXX." "X...X" "....X" "...X." "..X.." ".X..." "XXXXX" },
    { '3',  ".XXX." "X...X" "....X" "..XX." "....X" "X...X" ".XXX." },
    { '4',  "...X." "..XX." ".X.X." "X..X." "XXXXX" "...X." "...X." },
    { '5',  "XXXXX" "X...." "XXXX." "....X" "....X" "X...X" ".XXX." },
    { '6',  "..XX." ".X..." "X...." "XXXX." "X...X" "X...X" ".XXX." },
    { '7',  "XXXXX" "....X" "...X." "..X.." "..X.." "..X.." "..X.." },
    { '8',  ".XXX." "X...X" "X...X" ".XXX." "X...X" "X...X" ".XXX." },
    { '9',  ".XXX." "X...X" "X...X" ".XXXX" "....X" "...X." ".XX.." },
    { ':',  "....." "..XX." "..XX." "....." "..XX." "..XX." "....." },
    { ';',  "....." "..XX." "..XX." "....." "..XX." "..X.." ".X..." },
    { '<',  "...X." "..X.." ".X..." "X...." ".X..." "..X.." "...X." },
    { '=',  "....." "....." "XXXXX" "....." "XXXXX" "....." "....." },
    { '>',  ".X..." "..X.." "...X." "....X" "...X." "..X.." ".X..." },
    { '?',  ".XXX." "X...X" "....X" "...X." "..X.." "....." "..X.." },
    { '%',  "XX..." "XX..X" "...X." "..X.." ".X..." "X..XX" "...XX" },
    { 'A',  "..X.." ".X.X." "X...X" "X...X" "XXXXX" "X...X" "X...X" },
    { 'B',  "XXXX." "X...X" "X...X" "XXXX." "X...X" "X...X" "XXXX." },
    { 'C',  ".XXX." "X...X" "X...." "X...." "X...." "X...X" ".XXX." },
    { 'D',  "XXXX." "X...X" "X...X" "X...X" "X...X" "X...X" "XXXX." },
    { 'E',  "XXXXX" "X...." "X...." "XXXX." "X...." "X...." "XXXXX" },
    { 'F',  "XXXXX" "X...." "X...." "XXXX." "X...." "X...." "X...." },
    { 'G',  ".XXX." "X...X" "X...." "X.XXX" "X...X" "X...X" ".XXXX" },
    { 'H',  "X...X" "X...X" "X...X" "XXXXX" "X...X" "X...X" "X...X" },
    { 'I',  ".XXX." "..X.." "..X.." "..X.." "..X.." "..X.." ".XXX." },
    { 'J',  "..XXX" "...X." "...X." "...X." "...X." "X..X." ".XX.." },
    { 'K',  "X...X" "X..X." "X.X.." "XX..." "X.X.." "X..X." "X...X" },
    { 'L',  "X...." "X...." "X...." "X...." "X...." "X...." "XXXXX" },
    { 'M',  "X...X" "XX.XX" "X.X.X" "X.X.X" "X...X" "X...X" "X...X" },
    { 'N',  "X...X" "XX..X" "X.X.X" "X..XX" "X...X" "X...X" "X...X" },
    { 'O',  ".XXX." "X...X" "X...X" "X...X" "X...X" "X...X" ".XXX." },
    { 'P',  "XXXX." "X...X" "X...X" "XXXX." "X...." "X...." "X...." },
    { 'Q',  ".XXX." "X...X" "X...X" "X...X" "X.X.X" "X..X." ".XX.X" },
    { 'R',  "XXXX." "X...X" "X...X" "XXXX." "X.X.." "X..X." "X...X" },
    { 'S',  ".XXXX" "X...." "X...." ".XXX." "....X" "....X" "XXXX." },
    { 'T',  "XXXXX" "..X.." "..X.." "..X.." "..X.." "..X.." "..X.." },
    { 'U',  "X...X" "X...X" "X...X" "X...X" "X...X" "X...X" ".XXX." },
    { 'V',  "X...X" "X...X" "X...X" "X...X" "X...X" ".X.X." "..X.." },
    { 'W',  "X...X" "X...X" "X...X" "X.X.X" "X.X.X" "X.X.X" ".X.X." },
    { 'X',  "X...X" "X...X" ".X.X." "..X.." ".X.X." "X...X" "X...X" },
    { 'Y',  "X...X" "X...X" ".X.X." "..X.." "..X.." "..X.." "..X.." },
    { 'Z',  "XXXXX" "....X" "...X." "..X.." ".X..." "X...." "XXXXX" },
    { '[',  ".XXX." ".X..." ".X..." ".X..." ".X..." ".X..." ".XXX." },
    { ']',  ".XXX." "...X." "...X." "...X." "...X." "...X." ".XXX." },
    { '_',  "....." "....." "....." "....." "....." "....." "XXXXX" },
    /* Turkish */
    { 0x00C7 /* C-cedilla */,
            ".XXX." "X...X" "X...." "X...." "X...X" ".XXX." "..X.." },
    { 0x011E /* G-breve */,
            "X...X" ".XXX." ".XXXX" "X...." "X.XXX" "X...X" ".XXXX" },
    { 0x0130 /* I-dot */,
            "..X.." "....." ".XXX." "..X.." "..X.." "..X.." ".XXX." },
    { 0x00D6 /* O-diaeresis */,
            ".X.X." "....." ".XXX." "X...X" "X...X" "X...X" ".XXX." },
    { 0x015E /* S-cedilla */,
            ".XXXX" "X...." ".XXX." "....X" "....X" "XXXX." "..X.." },
    { 0x00DC /* U-diaeresis */,
            ".X.X." "....." "X...X" "X...X" "X...X" "X...X" ".XXX." },
};

#define NGLYPH ((int)(sizeof(glyphs) / sizeof(glyphs[0])))

static unsigned char bitmap[FONT_TEX_W * FONT_TEX_H];
static int bitmap_built;

static void build_bitmap(void)
{
    int g, r, c;
    if (bitmap_built)
        return;
    bitmap_built = 1;
    memset(bitmap, 0, sizeof(bitmap));
    for (g = 0; g < NGLYPH; g++) {
        int cx = (g % GRID_COLS) * CELL_W;
        int cy = (g / GRID_COLS) * CELL_H;
        for (r = 0; r < 7; r++)
            for (c = 0; c < 5; c++)
                if (glyphs[g].px[r * 5 + c] == 'X')
                    bitmap[(cy + r) * FONT_TEX_W + cx + c] = 255;
    }
}

const unsigned char *font_bitmap(int *w, int *h)
{
    build_bitmap();
    *w = FONT_TEX_W;
    *h = FONT_TEX_H;
    return bitmap;
}

/* map a Unicode codepoint to a glyph slot (-1 = none) */
static int glyph_index(unsigned cp)
{
    int i;
    /* fold lowercase to uppercase */
    if (cp >= 'a' && cp <= 'z')
        cp = cp - 'a' + 'A';
    switch (cp) {
    case 0x00E7: cp = 0x00C7; break;  /* c-cedilla    */
    case 0x011F: cp = 0x011E; break;  /* g-breve      */
    case 0x0131: cp = 'I';    break;  /* dotless i    */
    case 0x00F6: cp = 0x00D6; break;  /* o-diaeresis  */
    case 0x015F: cp = 0x015E; break;  /* s-cedilla    */
    case 0x00FC: cp = 0x00DC; break;  /* u-diaeresis  */
    default: break;
    }
    for (i = 0; i < NGLYPH; i++)
        if (glyphs[i].cp == cp)
            return i;
    return -1;
}

/* texture coordinates of a codepoint's 5x7 glyph box.
 * returns 0 if the glyph does not exist (caller should skip it). */
int font_glyph_uv(unsigned cp, float *u0, float *v0, float *u1, float *v1)
{
    int g = glyph_index(cp);
    int cx, cy;
    if (g < 0)
        return 0;
    cx = (g % GRID_COLS) * CELL_W;
    cy = (g / GRID_COLS) * CELL_H;
    *u0 = (float)cx / FONT_TEX_W;
    *v0 = (float)cy / FONT_TEX_H;
    *u1 = (float)(cx + 5) / FONT_TEX_W;
    *v1 = (float)(cy + 7) / FONT_TEX_H;
    return 1;
}

/* decode one UTF-8 codepoint, advancing *p (0 = end of string) */
unsigned font_next_cp(const char **p)
{
    unsigned c = (unsigned char)**p;
    if (!c)
        return 0;
    (*p)++;
    if (c < 0x80)
        return c;
    if ((c >> 5) == 0x6) {
        unsigned c2 = (unsigned char)**p;
        if ((c2 & 0xC0) == 0x80) {
            (*p)++;
            return ((c & 0x1F) << 6) | (c2 & 0x3F);
        }
        return '?';
    }
    if ((c >> 4) == 0xE) {
        unsigned c2 = (unsigned char)(*p)[0];
        unsigned c3 = (unsigned char)(*p)[1];
        if ((c2 & 0xC0) == 0x80 && (c3 & 0xC0) == 0x80) {
            *p += 2;
            return ((c & 0x0F) << 12) | ((c2 & 0x3F) << 6) | (c3 & 0x3F);
        }
        return '?';
    }
    /* skip continuation/invalid bytes */
    return '?';
}
