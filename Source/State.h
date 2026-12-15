#pragma once
#include <array>
#include <string_view>
namespace dwl {
struct Settings { int position=0; int hotkey=38; };
constexpr Settings Normalize(Settings s) { if(s.position<0||s.position>2)s.position=0; if(s.hotkey<2||s.hotkey>255)s.hotkey=38; return s; }
inline constexpr std::array<std::array<const char*,2>,3> paths{{
 {{"DWL\\DWL_Lantern_BackRight_OFF.nif","DWL\\DWL_Lantern_BackRight_ON_MaterialTest.nif"}},
 {{"DWL\\DWL_Lantern_FrontRight_OFF.nif","DWL\\DWL_Lantern_FrontRight_ON.nif"}},
 {{"DWL\\DWL_Lantern_FrontLeft_OFF.nif","DWL\\DWL_Lantern_FrontLeft_ON.nif"}}
}};
struct Session {
 Settings config{}; bool lit=false;
 constexpr const char* Path() const { return paths[Normalize(config).position][lit?1:0]; }
 constexpr bool Toggle(bool equipped) { if(!equipped)return false;lit=!lit;return true; }
 constexpr void Load(Settings s) { config=Normalize(s);lit=false; }
 constexpr void Change(Settings s) { config=Normalize(s); }
};
struct Capture {
 bool armed=false; int code=-1;
 void Begin(){armed=true;code=-1;}
 void Cancel(){armed=false;code=-1;}
 bool Feed(int k,bool down,bool keyboard){if(!armed||!down||!keyboard||k<1||k>255)return false;armed=false;code=k==1?-1:k;return true;}
 int Take(){auto v=code;code=-1;return v;}
};
}
