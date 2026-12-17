#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
namespace dwl {
struct HudColor{int r,g,b,a;};
struct HudTheme {
 int width=190,height=42,scale=100,padding=10,radius=5,border=0;
 int barY=26,barHeight=6,barRadius=2,textY=5;
 bool icon=false,showText=true;
 HudColor card{12,14,18,208},frame{152,126,82,255},track{70,72,76,255},fill{230,182,94,255},warning{225,102,72,255},label{245,237,219,255};
 std::string title="Lantern",on="ON",off="OFF";
};
constexpr bool CrossedLowFuel(std::uint32_t before,std::uint32_t after,std::uint32_t cap){
 return cap!=0&&100ull*before>=30ull*cap&&100ull*after<30ull*cap;
}
}
