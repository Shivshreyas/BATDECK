#pragma once
/* The cockpit palette, shared with the native test that checks text contrast (WCAG AA, 4.5:1 for body text). */
#include <stdint.h>

namespace ui_palette {
constexpr uint32_t Bg=0x1E1F20,RailBg=0x1E1F20,Card=0x2B2D30,RailOn=0x35383B,Line=0x3C4043,WarnBg=0x514832;
constexpr uint32_t Text=0xE3E3E3,Soft=0xD0D3D5,Muted=0xB5BBC2,Dim=0xAEB4B8;
constexpr uint32_t Accent=0xA8C7A0,Cyan=0xA8C7FA,Purple=0xC5AEE0,Amber=0xD8BD7F,Red=0xF2B8B5;
constexpr uint32_t PressedBg=0x254E3B,OkBg=0x1E6042,AlertBg=0x6E2633;
}
