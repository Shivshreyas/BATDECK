/*******************************************************************************
 * Size: 10 px
 * Bpp: 4
 * Opts: --font /usr/share/fonts/truetype/artifacts/manrope/Manrope_400Regular.ttf --size 10 --bpp 4 --format lvgl --range 0x20-0x7e,0xb0,0x2013-0x2014 --lv-include lvgl.h --lv-font-name cc_r10 -o cc_r10.c
 ******************************************************************************/

#ifdef LV_LVGL_H_INCLUDE_SIMPLE
#include "lvgl.h"
#else
#include "lvgl.h"
#endif

#ifndef CC_R10
#define CC_R10 1
#endif

#if CC_R10

/*-----------------
 *    BITMAPS
 *----------------*/

/*Store the image of the glyphs*/
static LV_ATTRIBUTE_LARGE_CONST const uint8_t glyph_bitmap[] = {
    /* U+0020 " " */

    /* U+0021 "!" */
    0xb0, 0xc, 0x53, 0x40,

    /* U+0022 "\"" */
    0x65, 0xb0, 0x10,

    /* U+0023 "#" */
    0x0, 0x8a, 0x42, 0xc0, 0x39, 0x34, 0x4, 0x2,
    0x8c, 0x98, 0xd7, 0xc6, 0x8, 0xc4, 0xca, 0x9c,
    0x60, 0x8, 0x43, 0x54, 0x0, 0x79, 0xaf, 0x8b,
    0xb4, 0x7, 0x8b, 0xdc, 0x6c, 0xa0, 0x8, 0xcc,
    0x98, 0x1, 0x0,

    /* U+0024 "$" */
    0x0, 0x32, 0x0, 0x51, 0x50, 0xe0, 0x81, 0x98,
    0xe4, 0x1f, 0x0, 0x43, 0x2e, 0xdb, 0x9, 0x5,
    0x50, 0x30, 0x88, 0x2, 0xdf, 0x49, 0x0, 0x5,
    0xe6, 0xc, 0xc7, 0xb0, 0x45, 0x4c, 0x80,

    /* U+0025 "%" */
    0xa, 0xb8, 0x0, 0xa0, 0x17, 0x2c, 0x48, 0x2b,
    0x40, 0x44, 0x6, 0x69, 0xd5, 0x4, 0xfb, 0xc6,
    0x17, 0x0, 0xa2, 0xc3, 0xb9, 0x70, 0x1, 0x2e,
    0x46, 0x5f, 0xa0, 0x27, 0x50, 0x18, 0x8, 0x83,
    0x6c, 0x4, 0x59, 0x85,

    /* U+0026 "&" */
    0x6, 0xcc, 0x38, 0x5, 0x59, 0x82, 0x0, 0xf2,
    0x80, 0x4b, 0x0, 0x18, 0xc8, 0x20, 0x60, 0x13,
    0xe3, 0xec, 0x40, 0xb0, 0x1c, 0xc, 0x14, 0x73,
    0x7, 0xa4,

    /* U+0027 "'" */
    0x65, 0x1,

    /* U+0028 "(" */
    0x0, 0xc5, 0x21, 0x16, 0x20, 0x4f, 0xe1, 0xce,
    0x2, 0x60, 0x26, 0x1a, 0xe0, 0x9e, 0x2, 0x66,
    0x8, 0xb0,

    /* U+0029 ")" */
    0x0, 0x95, 0x81, 0x74, 0x1, 0xaa, 0xf, 0xe0,
    0x20, 0x1f, 0x84, 0xc1, 0xf4, 0x35, 0x17, 0xc0,

    /* U+002A "*" */
    0x4, 0x50, 0x78, 0x97, 0x7e, 0x8, 0x80, 0x80,

    /* U+002B "+" */
    0x0, 0x31, 0x80, 0x61, 0x0, 0x92, 0xeb, 0xec,
    0x52, 0xeb, 0xec, 0x40, 0x3c,

    /* U+002C "," */
    0x1, 0x66, 0x39, 0xa, 0x80,

    /* U+002D "-" */
    0x4b, 0xb3, 0x0,

    /* U+002E "." */
    0x2a,

    /* U+002F "/" */
    0x0, 0x49, 0x0, 0x14, 0x80, 0x58, 0x0, 0x9a,
    0x0, 0xc4, 0x0, 0x29, 0x80, 0x1c, 0x0, 0x98,
    0x0,

    /* U+0030 "0" */
    0x5, 0xcc, 0x38, 0xc, 0xe6, 0x34, 0xd6, 0xc0,
    0x1e, 0xa0, 0x1f, 0xfc, 0x65, 0xc0, 0x7, 0xa8,
    0xf6, 0x63, 0x4c,

    /* U+0031 "1" */
    0x1a, 0xb5, 0xe0, 0x44, 0x0, 0x7f, 0xf1, 0x0,

    /* U+0032 "2" */
    0x8, 0xcc, 0x20, 0x21, 0x66, 0x20, 0x1e, 0x0,
    0xa, 0x66, 0x20, 0x2, 0x98, 0x5, 0x54, 0x0,
    0xab, 0x18, 0x1, 0x58, 0xc0, 0x7, 0x5a, 0xcc,
    0x10,

    /* U+0033 "3" */
    0x3c, 0xcb, 0x4f, 0x30, 0xfc, 0x0, 0xb8, 0x30,
    0x50, 0xf3, 0x5, 0xbd, 0x80, 0x8, 0x5d, 0x94,
    0x9, 0xdb, 0xf3, 0xa4,

    /* U+0034 "4" */
    0x0, 0x24, 0x0, 0x6e, 0xa0, 0x8, 0x44, 0x40,
    0x13, 0x70, 0xa8, 0x2, 0xd4, 0xf0, 0x11, 0x40,
    0x31, 0x2e, 0x73, 0xa3, 0x66, 0x39, 0xd0,

    /* U+0035 "5" */
    0x1e, 0xcc, 0x48, 0x1b, 0x66, 0x24, 0x4, 0x3,
    0x9c, 0xef, 0x10, 0x1b, 0x6f, 0x60, 0x49, 0x80,
    0x6d, 0x51, 0xc0, 0x16, 0xa9, 0xd9, 0x88, 0x10,

    /* U+0036 "6" */
    0x5, 0xcc, 0x40, 0xc, 0xe6, 0x38, 0x16, 0xc0,
    0xc, 0x0, 0xea, 0xb6, 0x0, 0x25, 0xdb, 0xd0,
    0x28, 0x42, 0xb1, 0x70, 0x1, 0x7a, 0x3d, 0x98,
    0x5,

    /* U+0037 "7" */
    0x7c, 0xc6, 0xc3, 0xe6, 0x17, 0x0, 0x24, 0x40,
    0x1, 0x10, 0x1, 0x75, 0x0, 0x42, 0x40, 0x6,
    0xd0, 0xb, 0x5c, 0x0,

    /* U+0038 "8" */
    0x8, 0xcc, 0x28, 0x11, 0x33, 0x12, 0x0, 0x10,
    0xc, 0x41, 0xbd, 0x60, 0x63, 0xbd, 0x60, 0xb8,
    0x0, 0x53, 0x5c, 0x0, 0x29, 0x19, 0x66, 0x24,
    0x40,

    /* U+0039 "9" */
    0x6, 0xcc, 0x38, 0x16, 0xe6, 0x39, 0x1f, 0x40,
    0x1a, 0x6f, 0xa0, 0xe, 0xf2, 0xec, 0xbd, 0x0,
    0x2e, 0x59, 0xf8, 0x30, 0x3, 0x90, 0x1, 0x98,
    0xd3,

    /* U+003A ":" */
    0xcc, 0x6, 0x0,

    /* U+003B ";" */
    0xcc, 0x0, 0x7, 0x29, 0x80,

    /* U+003C "<" */
    0x0, 0x48, 0x2, 0x70, 0x14, 0x54, 0x14, 0x8c,
    0x1, 0x50, 0x1, 0x58, 0x0,

    /* U+003D "=" */
    0x8b, 0xbc, 0x71, 0x77, 0x8e, 0x2a, 0xb1, 0x80,

    /* U+003E ">" */
    0x9, 0x0, 0xaa, 0x80, 0x3, 0xc8, 0x1, 0xd9,
    0xb, 0xa1, 0xa, 0x10,

    /* U+003F "?" */
    0xa, 0xcc, 0x13, 0x66, 0x3e, 0x19, 0x80, 0x40,
    0x1a, 0xa4, 0x1, 0x5e, 0x60, 0x12, 0x0, 0x54,
    0x1, 0xb0, 0x0,

    /* U+0040 "@" */
    0x0, 0x1d, 0x5d, 0x94, 0x2, 0x5a, 0xbb, 0x89,
    0xc0, 0x1d, 0x2f, 0x56, 0xfa, 0x4, 0x61, 0x94,
    0x0, 0xd3, 0x0, 0xe7, 0xe, 0x12, 0x30, 0xdb,
    0x4b, 0x12, 0xe, 0xa6, 0xb8, 0xb8, 0x0, 0x2c,
    0xdd, 0xa8, 0x80, 0x0,

    /* U+0041 "A" */
    0x0, 0x3e, 0x0, 0x76, 0x30, 0x80, 0x42, 0x2f,
    0x70, 0x9, 0xfd, 0x74, 0x2, 0xd4, 0x0, 0x8,
    0x1, 0x37, 0x19, 0x1, 0x67, 0x32, 0xf0, 0xf7,
    0x0, 0x8, 0x80,

    /* U+0042 "B" */
    0x4d, 0xcc, 0x58, 0x2, 0xb3, 0x1a, 0xc0, 0x18,
    0x4c, 0x2b, 0x31, 0x2a, 0x15, 0x98, 0xb9, 0x0,
    0xca, 0xa0, 0xc, 0x6c, 0x15, 0x98, 0xf8,

    /* U+0043 "C" */
    0x4, 0xcc, 0x98, 0xa, 0x37, 0x32, 0x4a, 0x91,
    0x0, 0x59, 0x11, 0x0, 0x21, 0x60, 0xf, 0x89,
    0x40, 0x21, 0x6a, 0x81, 0x0, 0x59, 0x94, 0x6e,
    0x64, 0xa0,

    /* U+0044 "D" */
    0x4d, 0xcc, 0x58, 0x80, 0x2b, 0x31, 0x14, 0x1,
    0xc6, 0x2, 0x1, 0xc6, 0xa0, 0x1f, 0xfc, 0x3,
    0x50, 0xc, 0x60, 0x21, 0x59, 0x88, 0xa0,

    /* U+0045 "E" */
    0x4d, 0xcc, 0x88, 0x2b, 0x32, 0x20, 0xf, 0xfe,
    0xd, 0x66, 0x1c, 0x1, 0x59, 0x87, 0x0, 0xfd,
    0x59, 0x91, 0x0,

    /* U+0046 "F" */
    0x4e, 0xcc, 0x50, 0x4e, 0x62, 0x80, 0x3f, 0xe9,
    0xcc, 0x10, 0x4e, 0x60, 0x80, 0x3f, 0xc0,

    /* U+0047 "G" */
    0x4, 0xcc, 0x94, 0xa, 0x37, 0x31, 0x25, 0x52,
    0x20, 0xe, 0x32, 0x40, 0x8, 0x84, 0x3, 0x3d,
    0xd1, 0x28, 0x1, 0xe4, 0x26, 0x4, 0x1, 0x1c,
    0x3f, 0xb9, 0x92, 0x0,

    /* U+0048 "H" */
    0x47, 0x0, 0xa4, 0x80, 0x3f, 0xf9, 0x55, 0x99,
    0x38, 0x2, 0xb3, 0x27, 0x0, 0xff, 0xe1, 0x80,

    /* U+0049 "I" */
    0x38, 0x0, 0xff, 0xe1, 0x0,

    /* U+004A "J" */
    0x0, 0xac, 0x3, 0xff, 0x91, 0x20, 0x21, 0x98,
    0xd8,

    /* U+004B "K" */
    0x47, 0x0, 0x51, 0x80, 0x53, 0xe6, 0x0, 0x7e,
    0x50, 0x6, 0x6b, 0x80, 0x44, 0xc0, 0x1b, 0xa2,
    0xc0, 0x32, 0x74, 0x80, 0x65, 0xe8,

    /* U+004C "L" */
    0x38, 0x0, 0xff, 0xeb, 0x36, 0x62, 0xc0,

    /* U+004D "M" */
    0x49, 0x0, 0xc7, 0x60, 0xc0, 0x1a, 0x80, 0x8,
    0xc0, 0x1, 0x30, 0x6, 0xe8, 0x0, 0xdc, 0x1,
    0x62, 0x6, 0x20, 0x4, 0xdc, 0x98, 0x1, 0x84,
    0x21, 0x80, 0x3a, 0x58, 0x40, 0x0,

    /* U+004E "N" */
    0x4b, 0x0, 0xa4, 0x81, 0x54, 0x1, 0xd3, 0x20,
    0xf, 0x4c, 0x0, 0x72, 0x99, 0x0, 0x74, 0xc8,
    0x3, 0x88, 0xdc, 0x3, 0xa0, 0xc0,

    /* U+004F "O" */
    0x4, 0xcc, 0x98, 0xa, 0x37, 0x32, 0x5a, 0x91,
    0x0, 0x5f, 0x12, 0x0, 0x42, 0xe0, 0x1f, 0x12,
    0x80, 0x42, 0xf5, 0x2, 0x0, 0xbe, 0x28, 0xdc,
    0xc9, 0x40,

    /* U+0050 "P" */
    0x4d, 0xcc, 0x58, 0x85, 0x66, 0x3e, 0x0, 0x32,
    0x10, 0x6, 0x53, 0xa, 0xcb, 0xf8, 0xa, 0xcb,
    0xa0, 0xf, 0xfe, 0x8,

    /* U+0051 "Q" */
    0x4, 0xcc, 0x98, 0xa, 0x37, 0x32, 0x5a, 0x91,
    0x0, 0x5f, 0x12, 0x0, 0x42, 0xe0, 0x1f, 0x12,
    0x80, 0xc, 0xcf, 0x50, 0x20, 0x39, 0xa5, 0x1b,
    0x9c, 0xfc, 0x9, 0x99, 0x44, 0x0,

    /* U+0052 "R" */
    0x4d, 0xcc, 0x58, 0x85, 0x66, 0x3e, 0x0, 0x32,
    0x10, 0x6, 0x53, 0xa, 0xcc, 0x4c, 0x5, 0x66,
    0x0, 0x3c, 0xa8, 0x1, 0xaf, 0xc0,

    /* U+0053 "S" */
    0x8, 0xcc, 0x50, 0x20, 0xe6, 0x50, 0x22, 0x0,
    0x35, 0xa9, 0x63, 0x89, 0x85, 0x68, 0xea, 0x90,
    0xb, 0x64, 0xa4, 0x0, 0xd, 0x98, 0x19, 0x88,
    0xb0,

    /* U+0054 "T" */
    0xac, 0xdd, 0x65, 0x53, 0x2e, 0x32, 0x80, 0x3f,
    0xfb, 0x0,

    /* U+0055 "U" */
    0x47, 0x0, 0x99, 0x40, 0x3f, 0xfa, 0x3e, 0x1,
    0x8, 0x91, 0x2, 0x3, 0x68, 0x1f, 0xb9, 0xbe,
    0x0,

    /* U+0056 "V" */
    0xb0, 0xd, 0x98, 0x40, 0x1, 0xa2, 0xe8, 0x2,
    0xec, 0x4a, 0x0, 0x43, 0x4, 0x32, 0x50, 0x5,
    0xd9, 0x74, 0x0, 0x69, 0x88, 0x1, 0x30, 0x80,
    0x0,

    /* U+0057 "W" */
    0xb1, 0x0, 0x69, 0x80, 0x2c, 0x71, 0x0, 0x4d,
    0x0, 0x21, 0x5c, 0x4, 0x9c, 0x3, 0x30, 0x11,
    0x3, 0x14, 0x0, 0x98, 0x0, 0x11, 0x11, 0xc,
    0xd8, 0x80, 0xc, 0x61, 0xc, 0x40, 0xc, 0x93,
    0x80, 0x92, 0x60, 0x11, 0x3, 0x80, 0xa, 0xc0,
    0x0,

    /* U+0058 "X" */
    0x85, 0x0, 0x24, 0xc4, 0x80, 0x22, 0x1, 0x13,
    0x12, 0x20, 0x86, 0x65, 0x0, 0x84, 0x3, 0x29,
    0xe3, 0x0, 0xcc, 0x3d, 0xc, 0x40, 0x1, 0xf6,

    /* U+0059 "Y" */
    0xb2, 0x0, 0x42, 0x44, 0x0, 0x51, 0x6, 0x25,
    0x10, 0x0, 0x44, 0x92, 0x0, 0xc, 0x3c, 0x3,
    0x13, 0x0, 0x7f, 0xf0, 0x80,

    /* U+005A "Z" */
    0x4c, 0xcb, 0x9d, 0x33, 0x22, 0x70, 0xa, 0x24,
    0x2, 0x14, 0x50, 0xa, 0xfc, 0x2, 0x31, 0x30,
    0xa, 0x24, 0x2, 0x54, 0xec, 0xc3, 0x80,

    /* U+005B "[" */
    0x8b, 0x31, 0xa3, 0x0, 0xff, 0xe8, 0x69, 0x80,

    /* U+005C "\\" */
    0x47, 0x0, 0x26, 0x0, 0x4e, 0x1, 0x29, 0x80,
    0x31, 0x0, 0x9, 0xa0, 0x1, 0x60, 0x9, 0x48,

    /* U+005D "]" */
    0x2b, 0x92, 0xb3, 0x0, 0xff, 0xe7, 0x95, 0x80,

    /* U+005E "^" */
    0x2, 0xb0, 0x0, 0xcf, 0xd0, 0x44, 0xa7, 0x3c,
    0x90, 0x23, 0x80,

    /* U+005F "_" */
    0xbb, 0xf3, 0x0,

    /* U+0060 "`" */
    0x13, 0x1a,

    /* U+0061 "a" */
    0xa, 0xcc, 0x29, 0xe6, 0x52, 0x6a, 0xf4, 0x4b,
    0x29, 0x45, 0xb2, 0x64, 0x75, 0xf7, 0x64,

    /* U+0062 "b" */
    0x57, 0x0, 0xff, 0xb2, 0xf1, 0xc0, 0x2b, 0xcd,
    0x30, 0xc0, 0x7, 0xa0, 0x7, 0xd8, 0x0, 0xf4,
    0x1, 0xbc, 0xd3,

    /* U+0063 "c" */
    0x8, 0xcc, 0x38, 0x20, 0xe6, 0x38, 0x32, 0x80,
    0x12, 0x1, 0xf6, 0x50, 0x2, 0x1, 0x7, 0x31,
    0xc0,

    /* U+0064 "d" */
    0x0, 0xd0, 0x60, 0x1f, 0x46, 0x59, 0x82, 0xe,
    0x5b, 0x86, 0x50, 0x1, 0x0, 0x3e, 0xca, 0x0,
    0x20, 0x20, 0xe5, 0xb0, 0x0,

    /* U+0065 "e" */
    0x8, 0xcc, 0x38, 0x20, 0xe6, 0x38, 0xf1, 0x6a,
    0x8a, 0xc1, 0xf5, 0x4c, 0x5c, 0xa0, 0x5, 0x12,
    0xe, 0x64, 0x40,

    /* U+0066 "f" */
    0x6, 0xb4, 0xd, 0xb4, 0x75, 0xb4, 0x75, 0xb4,
    0x0, 0xff, 0xe2, 0x0,

    /* U+0067 "g" */
    0x8, 0xcb, 0xa3, 0x41, 0xcb, 0x60, 0xca, 0x0,
    0x20, 0x7, 0xd9, 0x40, 0x5, 0x4, 0x1c, 0xb6,
    0x0, 0x46, 0x59, 0x80, 0xc0, 0x1, 0xc, 0x43,
    0x31, 0x40,

    /* U+0068 "h" */
    0x55, 0x0, 0x7f, 0xd9, 0x78, 0xe0, 0x5, 0xbc,
    0xc1, 0x2, 0x0, 0x31, 0xc3, 0xc0, 0x2, 0x1,
    0xff, 0xc1,

    /* U+0069 "i" */
    0x27, 0x27, 0x38, 0x0, 0xff, 0x0,

    /* U+006A "j" */
    0x0, 0x50, 0x2, 0x80, 0x16, 0x1, 0xff, 0xc9,
    0x1d, 0xd0,

    /* U+006B "k" */
    0x47, 0x0, 0xff, 0xe0, 0xcb, 0x0, 0x4c, 0xc,
    0x3, 0x9b, 0x20, 0x10, 0x80, 0x76, 0xfd, 0x80,
    0x64, 0xda, 0x0,

    /* U+006C "l" */
    0x38, 0x0, 0xff, 0xe1, 0x0,

    /* U+006D "m" */
    0x5b, 0xb6, 0x2d, 0xe2, 0x81, 0x5f, 0xc5, 0xe4,
    0x87, 0x1, 0x38, 0x1, 0xc0, 0x3f, 0xf9, 0x80,

    /* U+006E "n" */
    0x59, 0xbc, 0x70, 0x2, 0xde, 0x60, 0x81, 0x0,
    0x18, 0xe1, 0xe0, 0x1, 0x0, 0xff, 0xe0, 0x80,

    /* U+006F "o" */
    0x8, 0xcc, 0x38, 0x20, 0xe6, 0x34, 0xf2, 0x80,
    0x1e, 0x80, 0x1e, 0xca, 0x0, 0x7a, 0x20, 0x73,
    0x1a, 0x60,

    /* U+0070 "p" */
    0x5a, 0xbc, 0x70, 0x0, 0xde, 0x69, 0x86, 0x0,
    0x3d, 0x0, 0x3e, 0xc0, 0x7, 0xa0, 0x2, 0xf3,
    0x4c, 0x32, 0xf1, 0xc0, 0x3f, 0xf8, 0x20,

    /* U+0071 "q" */
    0x8, 0xcb, 0xa3, 0x41, 0xcb, 0x60, 0xca, 0x0,
    0x20, 0x7, 0xd9, 0x40, 0x4, 0x4, 0x1c, 0xb7,
    0x0, 0x46, 0x59, 0x80, 0x7f, 0xf0, 0x40,

    /* U+0072 "r" */
    0x4a, 0xc4, 0x1, 0xc4, 0xc, 0x0, 0xff, 0xe1,
    0x0,

    /* U+0073 "s" */
    0x1b, 0xb8, 0xdf, 0x6e, 0xad, 0x36, 0xa, 0xa,
    0xee, 0x85, 0x43, 0x84, 0x47, 0xde, 0x40,

    /* U+0074 "t" */
    0x5, 0x0, 0xb8, 0x1, 0x4b, 0x6f, 0x4b, 0x6e,
    0x1, 0xff, 0xc1, 0xec, 0x70,

    /* U+0075 "u" */
    0x65, 0x0, 0x41, 0x80, 0x7f, 0xf0, 0x4c, 0x3,
    0x2e, 0x80, 0x14, 0xc, 0xd9, 0x6e, 0x0,

    /* U+0076 "v" */
    0xa1, 0x0, 0x5f, 0x38, 0x2e, 0xa6, 0x87, 0xb8,
    0x9, 0x8, 0x83, 0xe7, 0x40, 0xa, 0x8e, 0x0,

    /* U+0077 "w" */
    0xa1, 0xa, 0x40, 0x65, 0xc4, 0x1, 0xd0, 0xc4,
    0x7f, 0x3c, 0x30, 0x11, 0xc8, 0x82, 0x53, 0x0,
    0x15, 0x9d, 0xdc, 0x0, 0xd6, 0x3, 0x3, 0x0,

    /* U+0078 "x" */
    0x85, 0x2, 0xb0, 0x8e, 0x29, 0x90, 0x2, 0x73,
    0x48, 0x0, 0x26, 0x1, 0xbf, 0x34, 0x82, 0x24,
    0x6a, 0x40,

    /* U+0079 "y" */
    0xa1, 0x0, 0x58, 0x73, 0x0, 0x90, 0x26, 0x3,
    0x68, 0x0, 0x89, 0x88, 0x0, 0xab, 0x10, 0x8,
    0xdf, 0xc0, 0x31, 0x28, 0x4, 0x2c, 0x1, 0x93,
    0xc0, 0x20,

    /* U+007A "z" */
    0x6c, 0xc6, 0xd3, 0x66, 0x1a, 0xc0, 0x11, 0xc2,
    0x6, 0x2a, 0x0, 0x88, 0x0, 0x21, 0xaa, 0xe0,

    /* U+007B "{" */
    0x9, 0x90, 0x14, 0x80, 0x7f, 0x29, 0x81, 0xf8,
    0x36, 0x80, 0x4, 0x3, 0xfa, 0x40,

    /* U+007C "|" */
    0x1a, 0x0, 0xff, 0xe1, 0x0,

    /* U+007D "}" */
    0x6b, 0x6, 0x33, 0x7, 0x80, 0x7e, 0x3b, 0x7,
    0x10, 0x4a, 0x0, 0xfe, 0x6b, 0x30,

    /* U+007E "~" */
    0x8d, 0x65, 0x63, 0xdf, 0xb5,

    /* U+00B0 "°" */
    0x1a, 0xb3, 0x88, 0x5c, 0x0, 0x68, 0x85, 0xc0,

    /* U+2013 "–" */
    0x4b, 0xba, 0x0,

    /* U+2014 "—" */
    0x4b, 0xbf, 0x10
};


/*---------------------
 *  GLYPH DESCRIPTION
 *--------------------*/

static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {
    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id = 0 reserved */,
    {.bitmap_index = 0, .adv_w = 32, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 0, .adv_w = 50, .box_w = 1, .box_h = 8, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 4, .adv_w = 63, .box_w = 3, .box_h = 2, .ofs_x = 0, .ofs_y = 6},
    {.bitmap_index = 7, .adv_w = 147, .box_w = 9, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 42, .adv_w = 94, .box_w = 6, .box_h = 10, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 73, .adv_w = 144, .box_w = 9, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 109, .adv_w = 104, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 135, .adv_w = 34, .box_w = 2, .box_h = 2, .ofs_x = 0, .ofs_y = 6},
    {.bitmap_index = 137, .adv_w = 68, .box_w = 3, .box_h = 12, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 155, .adv_w = 68, .box_w = 3, .box_h = 12, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 171, .adv_w = 70, .box_w = 4, .box_h = 4, .ofs_x = 0, .ofs_y = 4},
    {.bitmap_index = 179, .adv_w = 92, .box_w = 6, .box_h = 5, .ofs_x = 0, .ofs_y = 1},
    {.bitmap_index = 192, .adv_w = 42, .box_w = 2, .box_h = 4, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 197, .adv_w = 67, .box_w = 4, .box_h = 1, .ofs_x = 0, .ofs_y = 3},
    {.bitmap_index = 200, .adv_w = 41, .box_w = 2, .box_h = 1, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 201, .adv_w = 62, .box_w = 4, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 218, .adv_w = 98, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 237, .adv_w = 62, .box_w = 3, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 245, .adv_w = 91, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 270, .adv_w = 88, .box_w = 5, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 290, .adv_w = 94, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 313, .adv_w = 92, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 337, .adv_w = 99, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 362, .adv_w = 80, .box_w = 5, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 382, .adv_w = 93, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 407, .adv_w = 99, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 432, .adv_w = 48, .box_w = 1, .box_h = 4, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 435, .adv_w = 49, .box_w = 1, .box_h = 8, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 440, .adv_w = 98, .box_w = 4, .box_h = 6, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 453, .adv_w = 120, .box_w = 6, .box_h = 3, .ofs_x = 1, .ofs_y = 2},
    {.bitmap_index = 461, .adv_w = 98, .box_w = 4, .box_h = 6, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 473, .adv_w = 84, .box_w = 5, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 492, .adv_w = 145, .box_w = 9, .box_h = 8, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 528, .adv_w = 101, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 555, .adv_w = 98, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 578, .adv_w = 114, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 604, .adv_w = 107, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 627, .adv_w = 91, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 646, .adv_w = 81, .box_w = 5, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 661, .adv_w = 113, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 689, .adv_w = 110, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 705, .adv_w = 37, .box_w = 2, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 710, .adv_w = 74, .box_w = 4, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 719, .adv_w = 95, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 741, .adv_w = 82, .box_w = 5, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 748, .adv_w = 134, .box_w = 8, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 778, .adv_w = 110, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 800, .adv_w = 116, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 826, .adv_w = 97, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 846, .adv_w = 116, .box_w = 7, .box_h = 9, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 876, .adv_w = 101, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 898, .adv_w = 99, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 923, .adv_w = 95, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 933, .adv_w = 112, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 950, .adv_w = 97, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 975, .adv_w = 150, .box_w = 10, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1016, .adv_w = 97, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1040, .adv_w = 89, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1061, .adv_w = 98, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1084, .adv_w = 65, .box_w = 3, .box_h = 12, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 1092, .adv_w = 62, .box_w = 4, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1108, .adv_w = 65, .box_w = 3, .box_h = 12, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 1116, .adv_w = 107, .box_w = 5, .box_h = 4, .ofs_x = 1, .ofs_y = 4},
    {.bitmap_index = 1127, .adv_w = 106, .box_w = 7, .box_h = 1, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 1130, .adv_w = 78, .box_w = 2, .box_h = 2, .ofs_x = 1, .ofs_y = 9},
    {.bitmap_index = 1132, .adv_w = 89, .box_w = 5, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1147, .adv_w = 95, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1166, .adv_w = 89, .box_w = 6, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1183, .adv_w = 95, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1204, .adv_w = 94, .box_w = 6, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1223, .adv_w = 57, .box_w = 4, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1235, .adv_w = 95, .box_w = 6, .box_h = 9, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 1261, .adv_w = 95, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1279, .adv_w = 37, .box_w = 2, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1285, .adv_w = 40, .box_w = 3, .box_h = 11, .ofs_x = -1, .ofs_y = -3},
    {.bitmap_index = 1295, .adv_w = 79, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1314, .adv_w = 37, .box_w = 2, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1319, .adv_w = 136, .box_w = 8, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1335, .adv_w = 95, .box_w = 6, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1351, .adv_w = 95, .box_w = 6, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1369, .adv_w = 95, .box_w = 6, .box_h = 9, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 1392, .adv_w = 95, .box_w = 6, .box_h = 9, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 1415, .adv_w = 58, .box_w = 4, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1424, .adv_w = 84, .box_w = 5, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1439, .adv_w = 64, .box_w = 4, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1452, .adv_w = 95, .box_w = 6, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1467, .adv_w = 81, .box_w = 5, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1483, .adv_w = 123, .box_w = 8, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1507, .adv_w = 84, .box_w = 6, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1525, .adv_w = 84, .box_w = 6, .box_h = 9, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 1551, .adv_w = 85, .box_w = 5, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1567, .adv_w = 67, .box_w = 3, .box_h = 12, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 1581, .adv_w = 41, .box_w = 2, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1586, .adv_w = 67, .box_w = 3, .box_h = 12, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 1600, .adv_w = 106, .box_w = 5, .box_h = 2, .ofs_x = 1, .ofs_y = 2},
    {.bitmap_index = 1605, .adv_w = 72, .box_w = 4, .box_h = 4, .ofs_x = 0, .ofs_y = 4},
    {.bitmap_index = 1613, .adv_w = 86, .box_w = 5, .box_h = 1, .ofs_x = 0, .ofs_y = 3},
    {.bitmap_index = 1616, .adv_w = 125, .box_w = 8, .box_h = 1, .ofs_x = 0, .ofs_y = 3}
};

/*---------------------
 *  CHARACTER MAPPING
 *--------------------*/

static const uint16_t unicode_list_1[] = {
    0x0, 0x1f63, 0x1f64
};

/*Collect the unicode lists and glyph_id offsets*/
static const lv_font_fmt_txt_cmap_t cmaps[] =
{
    {
        .range_start = 32, .range_length = 95, .glyph_id_start = 1,
        .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY
    },
    {
        .range_start = 176, .range_length = 8037, .glyph_id_start = 96,
        .unicode_list = unicode_list_1, .glyph_id_ofs_list = NULL, .list_length = 3, .type = LV_FONT_FMT_TXT_CMAP_SPARSE_TINY
    }
};

/*-----------------
 *    KERNING
 *----------------*/


/*Pair left and right glyphs for kerning*/
static const uint8_t kern_pair_glyph_ids[] =
{
    3, 13,
    3, 15,
    3, 68,
    3, 69,
    3, 70,
    3, 72,
    3, 80,
    3, 82,
    3, 84,
    5, 5,
    5, 10,
    5, 13,
    5, 15,
    5, 62,
    5, 94,
    8, 5,
    8, 8,
    8, 21,
    9, 5,
    9, 24,
    10, 87,
    10, 88,
    13, 18,
    14, 20,
    14, 21,
    14, 34,
    14, 43,
    14, 53,
    14, 55,
    14, 56,
    14, 57,
    14, 58,
    14, 89,
    15, 18,
    16, 16,
    16, 66,
    16, 68,
    16, 69,
    16, 70,
    16, 78,
    16, 79,
    16, 80,
    16, 81,
    16, 84,
    16, 89,
    18, 13,
    18, 15,
    18, 98,
    19, 21,
    19, 34,
    21, 3,
    21, 8,
    21, 10,
    21, 13,
    21, 15,
    21, 21,
    21, 26,
    21, 62,
    21, 94,
    22, 19,
    23, 18,
    23, 26,
    24, 13,
    24, 14,
    24, 15,
    24, 21,
    24, 24,
    24, 34,
    24, 97,
    26, 13,
    26, 15,
    26, 24,
    27, 16,
    34, 3,
    34, 5,
    34, 8,
    34, 14,
    34, 21,
    34, 34,
    34, 36,
    34, 40,
    34, 48,
    34, 50,
    34, 52,
    34, 53,
    34, 54,
    34, 55,
    34, 56,
    34, 58,
    34, 71,
    34, 85,
    34, 87,
    34, 88,
    34, 90,
    35, 13,
    35, 15,
    35, 53,
    35, 55,
    35, 56,
    35, 57,
    35, 58,
    36, 5,
    36, 10,
    36, 13,
    36, 15,
    36, 21,
    36, 34,
    36, 52,
    36, 55,
    36, 56,
    36, 57,
    36, 58,
    36, 62,
    36, 94,
    37, 10,
    37, 13,
    37, 15,
    37, 21,
    37, 34,
    37, 53,
    37, 55,
    37, 56,
    37, 57,
    37, 58,
    37, 59,
    37, 62,
    37, 94,
    38, 5,
    38, 36,
    38, 40,
    38, 48,
    38, 50,
    38, 52,
    39, 13,
    39, 15,
    39, 21,
    39, 34,
    39, 43,
    39, 66,
    39, 68,
    39, 69,
    39, 70,
    39, 80,
    39, 82,
    40, 13,
    40, 15,
    40, 21,
    40, 34,
    40, 53,
    40, 55,
    40, 56,
    40, 57,
    40, 58,
    42, 58,
    43, 13,
    43, 15,
    43, 21,
    43, 34,
    44, 1,
    44, 5,
    44, 14,
    44, 36,
    44, 40,
    44, 48,
    44, 50,
    44, 52,
    44, 68,
    44, 69,
    44, 70,
    44, 72,
    44, 80,
    44, 82,
    44, 84,
    44, 85,
    44, 86,
    44, 90,
    45, 1,
    45, 3,
    45, 8,
    45, 10,
    45, 14,
    45, 40,
    45, 48,
    45, 50,
    45, 53,
    45, 55,
    45, 56,
    45, 58,
    45, 62,
    45, 71,
    45, 85,
    45, 87,
    45, 88,
    45, 90,
    45, 94,
    48, 10,
    48, 13,
    48, 15,
    48, 21,
    48, 34,
    48, 53,
    48, 55,
    48, 56,
    48, 57,
    48, 58,
    48, 62,
    48, 89,
    48, 94,
    49, 10,
    49, 13,
    49, 15,
    49, 21,
    49, 34,
    49, 43,
    49, 57,
    49, 62,
    49, 66,
    49, 68,
    49, 69,
    49, 70,
    49, 71,
    49, 80,
    49, 94,
    50, 10,
    50, 13,
    50, 15,
    50, 21,
    50, 34,
    50, 53,
    50, 55,
    50, 56,
    50, 57,
    50, 58,
    50, 62,
    50, 89,
    50, 94,
    51, 36,
    51, 58,
    52, 5,
    52, 10,
    52, 13,
    52, 15,
    52, 52,
    52, 55,
    52, 56,
    52, 57,
    52, 58,
    52, 62,
    52, 90,
    52, 94,
    53, 1,
    53, 13,
    53, 14,
    53, 15,
    53, 21,
    53, 27,
    53, 28,
    53, 34,
    53, 43,
    53, 53,
    53, 58,
    53, 66,
    53, 68,
    53, 69,
    53, 70,
    53, 72,
    53, 78,
    53, 79,
    53, 80,
    53, 81,
    53, 82,
    53, 83,
    53, 84,
    53, 86,
    53, 87,
    53, 88,
    53, 89,
    53, 90,
    53, 91,
    54, 5,
    54, 13,
    54, 15,
    54, 21,
    54, 34,
    54, 52,
    55, 5,
    55, 13,
    55, 14,
    55, 15,
    55, 21,
    55, 27,
    55, 28,
    55, 34,
    55, 36,
    55, 40,
    55, 43,
    55, 48,
    55, 50,
    55, 52,
    55, 66,
    55, 68,
    55, 69,
    55, 70,
    55, 72,
    55, 74,
    55, 77,
    55, 78,
    55, 79,
    55, 80,
    55, 81,
    55, 82,
    55, 84,
    55, 86,
    55, 87,
    55, 88,
    55, 89,
    55, 91,
    56, 5,
    56, 13,
    56, 14,
    56, 15,
    56, 21,
    56, 27,
    56, 28,
    56, 34,
    56, 36,
    56, 40,
    56, 43,
    56, 48,
    56, 50,
    56, 52,
    56, 66,
    56, 68,
    56, 69,
    56, 70,
    56, 72,
    56, 74,
    56, 77,
    56, 78,
    56, 79,
    56, 80,
    56, 81,
    56, 82,
    56, 84,
    56, 86,
    56, 87,
    56, 88,
    56, 89,
    56, 91,
    57, 5,
    57, 14,
    57, 16,
    57, 36,
    57, 40,
    57, 48,
    57, 50,
    57, 52,
    57, 53,
    57, 68,
    57, 69,
    57, 70,
    57, 80,
    58, 1,
    58, 5,
    58, 13,
    58, 14,
    58, 15,
    58, 21,
    58, 27,
    58, 28,
    58, 34,
    58, 36,
    58, 40,
    58, 42,
    58, 43,
    58, 48,
    58, 50,
    58, 52,
    58, 53,
    58, 57,
    58, 58,
    58, 66,
    58, 67,
    58, 68,
    58, 69,
    58, 70,
    58, 72,
    58, 78,
    58, 79,
    58, 80,
    58, 81,
    58, 82,
    58, 83,
    58, 84,
    58, 86,
    58, 87,
    58, 88,
    58, 89,
    58, 90,
    58, 91,
    59, 53,
    59, 87,
    59, 88,
    60, 5,
    60, 24,
    62, 87,
    62, 88,
    66, 3,
    66, 8,
    66, 10,
    66, 53,
    66, 55,
    66, 56,
    66, 58,
    66, 62,
    66, 87,
    66, 88,
    66, 90,
    66, 94,
    67, 3,
    67, 8,
    67, 10,
    67, 13,
    67, 15,
    67, 21,
    67, 26,
    67, 34,
    67, 53,
    67, 55,
    67, 56,
    67, 57,
    67, 58,
    67, 62,
    67, 84,
    67, 87,
    67, 88,
    67, 89,
    67, 90,
    67, 91,
    67, 94,
    68, 3,
    68, 8,
    68, 10,
    68, 13,
    68, 15,
    68, 53,
    68, 55,
    68, 56,
    68, 58,
    68, 62,
    68, 66,
    68, 68,
    68, 69,
    68, 70,
    68, 74,
    68, 77,
    68, 80,
    68, 90,
    68, 94,
    69, 58,
    70, 9,
    70, 10,
    70, 13,
    70, 15,
    70, 53,
    70, 55,
    70, 56,
    70, 58,
    70, 60,
    70, 62,
    70, 66,
    70, 78,
    70, 79,
    70, 81,
    70, 87,
    70, 88,
    70, 89,
    70, 90,
    70, 92,
    70, 94,
    71, 8,
    71, 13,
    71, 15,
    71, 42,
    71, 53,
    71, 66,
    71, 67,
    71, 68,
    71, 69,
    71, 70,
    71, 73,
    71, 74,
    71, 76,
    71, 77,
    71, 80,
    72, 53,
    72, 58,
    73, 3,
    73, 8,
    73, 10,
    73, 53,
    73, 62,
    73, 94,
    74, 8,
    76, 14,
    76, 68,
    76, 69,
    76, 70,
    76, 80,
    76, 82,
    76, 84,
    77, 8,
    78, 3,
    78, 8,
    78, 10,
    78, 53,
    78, 58,
    78, 62,
    78, 68,
    78, 69,
    78, 70,
    78, 80,
    78, 90,
    78, 94,
    79, 3,
    79, 8,
    79, 10,
    79, 53,
    79, 58,
    79, 62,
    79, 68,
    79, 69,
    79, 70,
    79, 80,
    79, 90,
    79, 94,
    80, 3,
    80, 8,
    80, 10,
    80, 13,
    80, 15,
    80, 21,
    80, 26,
    80, 34,
    80, 53,
    80, 55,
    80, 56,
    80, 57,
    80, 58,
    80, 62,
    80, 84,
    80, 87,
    80, 88,
    80, 89,
    80, 90,
    80, 91,
    80, 94,
    81, 3,
    81, 8,
    81, 10,
    81, 13,
    81, 15,
    81, 21,
    81, 26,
    81, 34,
    81, 53,
    81, 55,
    81, 56,
    81, 57,
    81, 58,
    81, 62,
    81, 84,
    81, 87,
    81, 88,
    81, 89,
    81, 90,
    81, 91,
    81, 94,
    82, 58,
    83, 10,
    83, 13,
    83, 15,
    83, 58,
    83, 62,
    83, 66,
    83, 68,
    83, 69,
    83, 70,
    83, 72,
    83, 80,
    83, 84,
    83, 90,
    83, 94,
    84, 3,
    84, 8,
    84, 10,
    84, 53,
    84, 55,
    84, 56,
    84, 58,
    84, 62,
    84, 87,
    84, 88,
    84, 89,
    84, 90,
    84, 94,
    85, 58,
    85, 68,
    85, 69,
    85, 70,
    85, 80,
    85, 90,
    86, 58,
    87, 9,
    87, 10,
    87, 13,
    87, 15,
    87, 21,
    87, 34,
    87, 53,
    87, 58,
    87, 60,
    87, 62,
    87, 66,
    87, 68,
    87, 69,
    87, 70,
    87, 72,
    87, 80,
    87, 82,
    87, 84,
    87, 90,
    87, 92,
    87, 94,
    88, 9,
    88, 10,
    88, 13,
    88, 15,
    88, 21,
    88, 34,
    88, 53,
    88, 58,
    88, 60,
    88, 62,
    88, 66,
    88, 68,
    88, 69,
    88, 70,
    88, 72,
    88, 80,
    88, 82,
    88, 84,
    88, 90,
    88, 92,
    88, 94,
    89, 53,
    89, 58,
    89, 66,
    89, 68,
    89, 69,
    89, 70,
    89, 72,
    89, 80,
    89, 82,
    89, 87,
    89, 88,
    90, 13,
    90, 15,
    90, 21,
    90, 34,
    90, 53,
    90, 58,
    90, 66,
    90, 68,
    90, 69,
    90, 70,
    90, 71,
    90, 72,
    90, 80,
    90, 85,
    91, 53,
    91, 58,
    91, 66,
    91, 68,
    91, 69,
    91, 70,
    91, 80,
    91, 82,
    91, 90,
    92, 5,
    92, 24,
    94, 87,
    94, 88,
    97, 18,
    97, 21,
    97, 24,
    97, 34
};

/* Kerning between the respective left and right glyphs
 * 4.4 format which needs to scaled with `kern_scale`*/
static const int8_t kern_pair_values[] =
{
    -34, -34, -5, -5, -5, -5, -5, -5,
    -5, 2, -10, -4, -4, -10, -10, -3,
    2, -19, -6, 4, -4, -4, -19, -6,
    2, -3, -5, -13, -7, -7, -8, -13,
    -3, -19, -22, -5, -8, -8, -8, -5,
    -5, -8, -5, -5, -3, -6, -6, -2,
    -3, -3, -5, -5, -6, -3, -3, 2,
    -2, -6, -6, -5, -2, -2, -11, -2,
    -11, -6, 4, -6, -2, -3, -3, -2,
    -13, -16, -3, -16, -6, 6, 6, -3,
    -3, -3, -3, -3, -10, -3, -11, -11,
    -10, -4, -3, -6, -6, -8, -5, -5,
    -3, -5, -5, -5, -5, 5, -10, -8,
    -8, -3, -3, 5, -3, -3, -5, -5,
    -10, -10, -10, -8, -8, -3, -3, -3,
    -5, -5, -5, -5, -1, -10, -10, -4,
    -4, -5, -5, -5, -4, -18, -18, -2,
    -2, -3, -3, -2, -2, -2, -2, -3,
    -8, -8, -3, -3, -3, -5, -5, -5,
    -5, -6, -8, -8, -3, -3, -3, -5,
    -8, -2, -5, -5, -5, -5, -6, -6,
    -6, -5, -6, -6, -3, -5, -6, -7,
    -8, -19, -19, -5, -13, -3, -3, -3,
    -16, -13, -13, -16, -5, -3, -4, -6,
    -6, -8, -5, -10, -8, -8, -3, -3,
    -3, -5, -5, -8, -5, -10, -3, -10,
    -10, -26, -26, -8, -8, -3, -5, -10,
    -4, -1, -1, -1, 6, -1, -10, -10,
    -5, -5, -3, -3, -3, -5, -5, -5,
    -5, -10, -3, -10, -2, -2, 2, -10,
    -4, -4, 2, -3, -3, -5, -5, -10,
    -2, -10, -5, -16, -16, -16, -3, -16,
    -14, -3, -13, 10, 5, -11, -13, -13,
    -13, -13, -8, -8, -13, -8, -13, -8,
    -10, -8, -10, -10, -11, -11, -10, -5,
    -3, -3, -5, -5, -5, -3, -10, -7,
    -10, -11, -8, -8, -11, -3, -3, -5,
    -3, -3, -3, -7, -10, -10, -10, -7,
    -3, -3, -5, -5, -10, -5, -7, -5,
    -5, -5, -5, -5, -3, -3, -10, -7,
    -10, -11, -8, -8, -11, -3, -3, -5,
    -3, -3, -3, -7, -10, -10, -10, -7,
    -3, -3, -5, -5, -10, -5, -7, -5,
    -5, -5, -5, -5, -3, -3, -5, 6,
    -5, -5, -5, -5, -3, 6, -3, -3,
    -3, -3, -6, -5, -22, -16, -22, -11,
    -6, -13, -11, -6, -6, -3, -13, -6,
    -6, -5, 5, -3, 5, -13, -3, -13,
    -13, -13, -13, -8, -8, -13, -8, -13,
    -6, -13, -6, -6, -6, -5, -6, -6,
    6, -10, -10, -6, 4, -4, -4, -3,
    -3, -3, -10, -5, -5, -10, -3, -3,
    -3, -5, -3, -3, -3, -6, -3, -3,
    2, -2, 2, -10, -5, -5, -3, -13,
    -6, -1, -3, -3, -3, -4, -3, -6,
    -3, -3, -6, -3, -3, -10, -5, -5,
    -10, -6, -1, -2, -2, -2, -2, -2,
    -2, -3, -6, -6, -2, -6, -3, -3,
    -10, -5, -5, -10, -2, -6, -2, -2,
    -2, -2, -3, -3, -3, -2, -2, -6,
    5, -8, -8, 5, 10, -2, 5, -3,
    -3, -3, 5, 2, 5, 2, -3, -8,
    -8, -3, -3, -3, -10, -3, -3, -5,
    -5, -2, -2, -2, -2, -5, -2, -5,
    -3, -6, -3, -10, -11, -3, -1, -1,
    -1, -1, -3, -3, -3, -6, -3, -10,
    -11, -3, -1, -1, -1, -1, -3, -3,
    -5, -5, -6, -3, -3, 2, -2, 2,
    -10, -5, -5, -3, -13, -6, -1, -3,
    -3, -2, -3, -3, -6, -5, -5, -6,
    -3, -3, 2, -2, 2, -10, -5, -5,
    -3, -13, -6, -1, -3, -3, -2, -3,
    -3, -6, -6, -3, -13, -13, -3, -3,
    -3, -2, -2, -2, -3, -2, -3, -1,
    -3, -3, -3, -4, -8, -5, -5, -10,
    -4, -3, -3, -3, -3, -4, -3, -3,
    -3, -3, -3, -2, -6, -6, -3, -13,
    -13, -2, -2, -10, -6, -6, -3, -5,
    -3, -3, -3, -3, -3, -3, -3, -1,
    -6, -3, -6, -3, -13, -13, -2, -2,
    -10, -6, -6, -3, -5, -3, -3, -3,
    -3, -3, -3, -3, -1, -6, -3, -8,
    -5, -3, -3, -3, -3, -3, -3, -3,
    -2, -2, -13, -13, -2, -2, -6, -6,
    -3, -3, -3, -3, 6, -2, -3, 6,
    -8, -6, -5, -6, -6, -6, -6, -5,
    -3, -6, 4, -4, -4, -3, 3, -5,
    3
};

/*Collect the kern pair's data in one place*/
static const lv_font_fmt_txt_kern_pair_t kern_pairs =
{
    .glyph_ids = kern_pair_glyph_ids,
    .values = kern_pair_values,
    .pair_cnt = 697,
    .glyph_ids_size = 0
};

/*--------------------
 *  ALL CUSTOM DATA
 *--------------------*/

#if LVGL_VERSION_MAJOR == 8
/*Store all the custom data of the font*/
static  lv_font_fmt_txt_glyph_cache_t cache;
#endif

#if LVGL_VERSION_MAJOR >= 8
static const lv_font_fmt_txt_dsc_t font_dsc = {
#else
static lv_font_fmt_txt_dsc_t font_dsc = {
#endif
    .glyph_bitmap = glyph_bitmap,
    .glyph_dsc = glyph_dsc,
    .cmaps = cmaps,
    .kern_dsc = &kern_pairs,
    .kern_scale = 16,
    .cmap_num = 2,
    .bpp = 4,
    .kern_classes = 0,
    .bitmap_format = 1,
#if LVGL_VERSION_MAJOR == 8
    .cache = &cache
#endif
};



/*-----------------
 *  PUBLIC FONT
 *----------------*/

/*Initialize a public general font descriptor*/
#if LVGL_VERSION_MAJOR >= 8
const lv_font_t cc_r10 = {
#else
lv_font_t cc_r10 = {
#endif
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,    /*Function pointer to get glyph's data*/
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,    /*Function pointer to get glyph's bitmap*/
    .line_height = 14,          /*The maximum line height required by the font*/
    .base_line = 3,             /*Baseline measured from the bottom of the line*/
#if !(LVGL_VERSION_MAJOR == 6 && LVGL_VERSION_MINOR == 0)
    .subpx = LV_FONT_SUBPX_NONE,
#endif
#if LV_VERSION_CHECK(7, 4, 0) || LVGL_VERSION_MAJOR >= 8
    .underline_position = 0,
    .underline_thickness = 0,
#endif
    .dsc = &font_dsc,          /*The custom font data. Will be accessed by `get_glyph_bitmap/dsc` */
#if LV_VERSION_CHECK(8, 2, 0) || LVGL_VERSION_MAJOR >= 9
    .fallback = NULL,
#endif
    .user_data = NULL,
};



#endif /*#if CC_R10*/

