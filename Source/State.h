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
 int hudMode=EventOnly, hudSeconds=5, hudX=1, hudY=94;
 int lightRadius=380, lightBrightness=135;
 constexpr bool operator==(const Settings&) const = default;
};
constexpr Settings Normalize(Settings s) {
 if(s.position<0||s.position>2)s.position=0;
 if(s.hotkey<2||s.hotkey>255)s.hotkey=38;
 s.burnMinutes=std::clamp(s.burnMinutes,1,180);
 if(s.hudMode<Always||s.hudMode>Off)s.hudMode=EventOnly;
 s.hudSeconds=std::clamp(s.hudSeconds,1,30);
 s.hudX=std::clamp(s.hudX,0,100);s.hudY=std::clamp(s.hudY,0,100);
 s.lightRadius=std::clamp(s.lightRadius,100,700);s.lightBrightness=std::clamp(s.lightBrightness,25,250);
 return s;
}
constexpr std::uint32_t Capacity(Settings s){return Normalize(s).burnMinutes*60000u;}
constexpr bool ShowHud(Settings s,bool equipped,bool playable,bool event){
 return equipped&&playable&&(s.hudMode==Always||(s.hudMode==EventOnly&&event));
}
struct ScreenPoint {float x,y;};
constexpr ScreenPoint HudAnchor(float screenWidth,float screenHeight,float cardWidth,float cardHeight,Settings s){
 s=Normalize(s);
 const auto axis=[](float screen,float card,int pct){
  const float inset=std::clamp((screen-card)*0.5f,0.0f,8.0f);
  return inset+std::max(0.0f,screen-card-2.0f*inset)*static_cast<float>(pct)/100.0f;
 };
 return {axis(screenWidth,cardWidth,s.hudX),axis(screenHeight,cardHeight,s.hudY)};
}
constexpr unsigned FuelPercent(std::uint32_t fuel,Settings s){
 const auto cap=Capacity(s);
 return static_cast<unsigned>((100ull*std::min(fuel,cap)+cap-1u)/cap);
}
inline constexpr std::array<std::array<const char*,2>,3> paths{{
 {{"DWL\\DWL_Lantern_BackRight_OFF.nif","DWL\\DWL_Lantern_BackRight_ON_MaterialTest.nif"}},
 {{"DWL\\DWL_Lantern_FrontRight_OFF.nif","DWL\\DWL_Lantern_FrontRight_ON.nif"}},
 {{"DWL\\DWL_Lantern_FrontLeft_OFF.nif","DWL\\DWL_Lantern_FrontLeft_ON.nif"}}
}};
inline constexpr std::array<std::array<const char*,2>,3> nordicPaths{{
 {{"DWL\\Nordic\\BackRight_OFF.nif","DWL\\Nordic\\BackRight_ON.nif"}},
 {{"DWL\\Nordic\\FrontRight_OFF.nif","DWL\\Nordic\\FrontRight_ON.nif"}},
 {{"DWL\\Nordic\\FrontLeft_OFF.nif","DWL\\Nordic\\FrontLeft_ON.nif"}}
}};
constexpr const char* ModelPath(int kind,int pos,bool on){
 const auto index=std::clamp(pos,0,2);
 return (kind==1?nordicPaths:paths)[index][on?1:0];
}
// Models authored ON/OFF carry their own visible/absent flames, so keeping
// the intended path does not depend on runtime child lookup or a cull flag.
constexpr const char* WornModelPath(int kind,int pos,int wornKind,bool lit){
 return ModelPath(kind,pos,lit&&kind==wornKind);
}

// Keep the flame-bearing model loaded. Visibility is switched on the
// equipped clone, not by asking Skyrim to reload the armor every toggle.
constexpr const char* EmbeddedModelPath(int kind,int pos){return ModelPath(kind,pos,true);}

struct LightTuning { float radius=380.0f, brightness=1.35f; };
constexpr LightTuning ComputeLightSettings(Settings s,std::uint32_t fuel){
 s=Normalize(s);
 const float fraction=std::min(1.0f,static_cast<float>(fuel)/Capacity(s));
 // Keep full intensity above 30%; dim smoothly from there to empty.
 const float t=std::clamp(fraction/.30f,0.f,1.f);
 const float remainingFactor=0.22f+0.78f*(t*t*(3.0f-2.0f*t));
 return {static_cast<float>(s.lightRadius),static_cast<float>(s.lightBrightness)*.01f*remainingFactor};
}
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
