#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <string_view>
namespace dwl {
enum HudMode { Always, EventOnly, Off };
struct Settings {
 int position=0, hotkey=38, burnMinutes=30;
 bool autoRefill=true;
 int hudMode=EventOnly, hudSeconds=5;
};
constexpr Settings Normalize(Settings s) {
 if(s.position<0||s.position>2)s.position=0;
 if(s.hotkey<2||s.hotkey>255)s.hotkey=38;
 s.burnMinutes=std::clamp(s.burnMinutes,1,180);
 if(s.hudMode<Always||s.hudMode>Off)s.hudMode=EventOnly;
 s.hudSeconds=std::clamp(s.hudSeconds,1,30);
 return s;
}
constexpr std::uint32_t Capacity(Settings s){return Normalize(s).burnMinutes*60000u;}
constexpr bool ShowHud(Settings s,bool equipped,bool playable,bool event){
 return equipped&&playable&&(s.hudMode==Always||(s.hudMode==EventOnly&&event));
}
inline constexpr std::array<std::array<const char*,2>,3> paths{{
 {{"DWL\\DWL_Lantern_BackRight_OFF.nif","DWL\\DWL_Lantern_BackRight_ON_MaterialTest.nif"}},
 {{"DWL\\DWL_Lantern_FrontRight_OFF.nif","DWL\\DWL_Lantern_FrontRight_ON.nif"}},
 {{"DWL\\DWL_Lantern_FrontLeft_OFF.nif","DWL\\DWL_Lantern_FrontLeft_ON.nif"}}
}};
struct Session {
 Settings config{};
 bool lit=false;
 std::uint32_t fuel=Capacity(config);
 constexpr const char* Path() const { return paths[Normalize(config).position][lit?1:0]; }
 constexpr bool Toggle(bool equipped) {
  if(!equipped||(!lit&&!fuel))return false;
  lit=!lit;return true;
 }
 constexpr void Load(Settings s) { config=Normalize(s);lit=false;fuel=Capacity(config); }
 constexpr void Restore(std::uint32_t remaining,bool on) {
  fuel=std::min(remaining,Capacity(config));lit=on&&fuel>0;
 }
 constexpr void Change(Settings s) {
  const auto old=Capacity(config);
  config=Normalize(s);
  fuel=static_cast<std::uint32_t>(static_cast<std::uint64_t>(fuel)*Capacity(config)/old);
 }
 constexpr void Refill(){fuel=Capacity(config);}
 constexpr bool Burn(std::uint32_t ms){
  if(!lit||ms==0)return false;
  if(ms<fuel){fuel-=ms;return false;}
  fuel=0;lit=false;return true;
 }
};
struct Capture {
 bool armed=false; int code=-1;
 void Begin(){armed=true;code=-1;}
 void Cancel(){armed=false;code=-1;}
 bool Feed(int k,bool down,bool keyboard){if(!armed||!down||!keyboard||k<1||k>255)return false;armed=false;code=k==1?-1:k;return true;}
 int Take(){auto v=code;code=-1;return v;}
};
}
