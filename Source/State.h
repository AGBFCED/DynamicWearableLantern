#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <string_view>
namespace dwl {
enum HudMode { Always=0, EventOnly=1, Off=2, WhileLit=3 };
enum HudStyle { VanillaHud, NordicHud, CustomHud };
struct Settings {
 int position=0, hotkey=38, burnMinutes=30;
 bool autoRefill=true;
 int hudMode=EventOnly, hudSeconds=5, hudX=1, hudY=94;
 int lightRadius=380, lightBrightness=135;
 int hudStyle=VanillaHud;
 int hudScale=100;
 bool hudLabel=true,hudPercent=true;
 int hudLength=100,hudHeight=100;
 int transferKey=37; // K
 int refillKey=27; // ]
 constexpr bool operator==(const Settings&) const = default;
};
// A persisted zero means the player deliberately left this action unbound.
// Missing INI entries still use the defaults in Settings.
constexpr bool ValidKey(int code){return code>=2&&code<=255;}
constexpr Settings Normalize(Settings s) {
 if(s.position<0||s.position>2)s.position=0;
 if(s.hotkey&&!ValidKey(s.hotkey))s.hotkey=38;
 if(s.transferKey&&(!ValidKey(s.transferKey)||s.transferKey==s.hotkey))s.transferKey=s.hotkey==37?38:37;
 if(s.refillKey&&(!ValidKey(s.refillKey)||s.refillKey==s.hotkey||s.refillKey==s.transferKey)){
  for(int code:{27,26,25})if(code!=s.hotkey&&code!=s.transferKey){s.refillKey=code;break;}
 }
 s.burnMinutes=std::clamp(s.burnMinutes,1,180);
 if(s.hudMode<Always||s.hudMode>WhileLit)s.hudMode=EventOnly;
 if(s.hudStyle<VanillaHud||s.hudStyle>CustomHud)s.hudStyle=VanillaHud;
 s.hudScale=std::clamp(s.hudScale,25,200);
 s.hudLength=std::clamp(s.hudLength,30,250);s.hudHeight=std::clamp(s.hudHeight,25,300);
 s.hudSeconds=std::clamp(s.hudSeconds,1,30);
 s.hudX=std::clamp(s.hudX,0,100);s.hudY=std::clamp(s.hudY,0,100);
 s.lightRadius=std::clamp(s.lightRadius,100,700);s.lightBrightness=std::clamp(s.lightBrightness,25,250);
 return s;
}
constexpr std::uint32_t Capacity(Settings s){return Normalize(s).burnMinutes*60000u;}
constexpr bool ShowHud(Settings s,bool equipped,bool playable,bool event,bool lit){
 return equipped&&playable&&(s.hudMode==Always||(s.hudMode==EventOnly&&event)||(s.hudMode==WhileLit&&lit));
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
using LanternPaths=std::array<std::array<const char*,2>,3>;
#define DWL_RACE_PATHS(race) LanternPaths{{ \
 {{"DWL\\" race "\\BackRight_OFF.nif","DWL\\" race "\\BackRight_ON.nif"}}, \
 {{"DWL\\" race "\\FrontRight_OFF.nif","DWL\\" race "\\FrontRight_ON.nif"}}, \
 {{"DWL\\" race "\\FrontLeft_OFF.nif","DWL\\" race "\\FrontLeft_ON.nif"}} \
}}
struct LanternFamily {std::uint32_t armor,addon;int rig;LanternPaths models;};
// Family identity controls equip/form paths. The five racial lanterns share
// the validated iron rig (same named clip, swing bone and embedded flame).
inline constexpr std::array lanternFamilies{
 LanternFamily{0x801,0x800,0,paths},
 LanternFamily{0x813,0x812,1,nordicPaths},
 LanternFamily{0x820,0x825,0,DWL_RACE_PATHS("Dunmer")},
 LanternFamily{0x821,0x826,0,DWL_RACE_PATHS("Altmer")},
 LanternFamily{0x822,0x827,0,DWL_RACE_PATHS("Dwemer")},
 LanternFamily{0x823,0x828,0,DWL_RACE_PATHS("Khajiit")},
 LanternFamily{0x824,0x829,0,DWL_RACE_PATHS("Argonian")}
};
#undef DWL_RACE_PATHS
inline constexpr int kLanternKinds=static_cast<int>(lanternFamilies.size());
constexpr bool ValidLanternKind(int kind){return kind>=0&&kind<kLanternKinds;}
constexpr int LanternRig(int kind){return ValidLanternKind(kind)?lanternFamilies[kind].rig:-1;}
constexpr const char* ModelPath(int kind,int pos,bool on){
 const auto index=std::clamp(pos,0,2);
 return lanternFamilies[ValidLanternKind(kind)?kind:0].models[index][on?1:0];
}
// Models authored ON/OFF carry their own visible/absent flames, so keeping
// the intended path does not depend on runtime child lookup or a cull flag.
constexpr const char* WornModelPath(int kind,int pos,int wornKind,bool lit){
 return ModelPath(kind,pos,lit&&kind==wornKind);
}

// Keep the flame-bearing model loaded. Visibility is switched on the
// equipped clone, not by asking Skyrim to reload the armor every toggle.
constexpr const char* EmbeddedModelPath(int kind,int pos){return ModelPath(kind,pos,true);}

// Visual tint is family-dependent even where the physical rig is shared.
// Keep the existing warm-white output of the original two lanterns.
struct LightTint {float r,g,b;};
inline constexpr std::array<LightTint,kLanternKinds> lanternTints{{
 {1.00f,.72f,.39f}, {1.00f,.72f,.39f}, {1.00f,.52f,.30f},
 {1.00f,.83f,.55f}, {.50f,.95f,.89f}, {.65f,.77f,1.00f},
 {.79f,1.00f,.56f}
}};
constexpr LightTint LanternTint(int kind){return lanternTints[ValidLanternKind(kind)?kind:0];}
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
 constexpr void ResetGameplay() { lit=false;fuel=Capacity(config); }
 constexpr void Load(Settings s) { config=Normalize(s);ResetGameplay(); }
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
enum class Binding { None, Light, Transfer, Refill };
constexpr Binding KeyAction(const Settings& s,int code){
 if(!ValidKey(code))return Binding::None;
 if(code==s.hotkey)return Binding::Light;
 if(code==s.transferKey)return Binding::Transfer;
 return !s.autoRefill&&code==s.refillKey?Binding::Refill:Binding::None;
}
constexpr bool BindKey(Settings& s,Binding target,int key){
 if((key!=0&&!ValidKey(key))||target==Binding::None||(target==Binding::Refill&&s.autoRefill))return false;
 const auto existing=KeyAction(s,key);
 if(existing!=Binding::None&&existing!=target)return false;
 if(target==Binding::Refill)s.refillKey=key;
 else if(target==Binding::Transfer)s.transferKey=key;
 else s.hotkey=key;
 s=Normalize(s);
 return true;
}
struct Capture {
 bool armed=false; int code=-1;
 void Begin(){armed=true;code=-1;}
 void Cancel(){armed=false;code=-1;}
 bool Feed(int k,bool down,bool keyboard){if(!armed||!down||!keyboard||k<1||k>255)return false;armed=false;code=k==1?0:k;return true;}
 int Take(){auto v=code;code=-1;return v;}
};
}
