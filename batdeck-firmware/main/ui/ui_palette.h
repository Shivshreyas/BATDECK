#pragma once
/* The cockpit palette, shared with the native test that checks text contrast (WCAG AA, 4.5:1 for body text). */
#include <stdint.h>

namespace ui_palette {
constexpr uint32_t Bg=0x1E1F20,RailBg=0x1E1F20,Card=0x2B2D30,RailOn=0x35383B,Line=0x3C4043,WarnBg=0x514832;
constexpr uint32_t Text=0xE3E3E3,Soft=0xD0D3D5,Muted=0xB5BBC2,Dim=0xAEB4B8;
constexpr uint32_t Accent=0xA8C7A0,Cyan=0xA8C7FA,Purple=0xC5AEE0,Amber=0xD8BD7F,Red=0xF2B8B5;
constexpr uint32_t PressedBg=0x254E3B,OkBg=0x1E6042,AlertBg=0x6E2633;
struct KeyTheme {
    const char *name;
    uint32_t background, tile, outline, text, pressed, accent;
};
constexpr KeyTheme KeyThemes[]={
    {"Graphite",0x1C1E20,0x2B2D30,0x3F4246,0xECEEF0,0x3F4246,0xECEEF0},
    {"Ink Blue",0x1A2531,0x26374A,0x40536B,0xEDF5FF,0x385672,0x9ED0FF},
    {"Clay Grey",0x292623,0x36312D,0x514842,0xFAF1EA,0x554338,0xF1C6A6},
    {"Plum Slate",0x272330,0x363041,0x514962,0xF4EFF9,0x534363,0xDBBAFF},
};
constexpr int KeyThemeCount=sizeof(KeyThemes)/sizeof(KeyThemes[0]);
}
