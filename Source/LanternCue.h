#pragma once
#include <algorithm>
#include <cstdint>
#include "State.h"

namespace dwl {
enum class ActionCue : std::uint8_t { None, Ignite, Snuff };
constexpr std::int64_t AudioLengthMs(ActionCue action){
 return action==ActionCue::Ignite?390:action==ActionCue::Snuff?365:0;
}
struct LanternCue {
 ActionCue action{ActionCue::None};
 std::int64_t started=0;
 std::int64_t audioStarted=-1;
 bool waitForMarker=false;
 bool marker=false;
 bool active() const {return action!=ActionCue::None;}
 constexpr void begin(ActionCue what,std::int64_t now){
  action=what;started=now;audioStarted=-1;waitForMarker=false;marker=false;
 }
 constexpr void cancel(){action=ActionCue::None;audioStarted=-1;marker=false;waitForMarker=false;}
 constexpr bool audioDue(std::int64_t now) const {
  if(action==ActionCue::None||audioStarted>=0||now<started)return false;
  return !waitForMarker||now-started>=(action==ActionCue::Ignite?235:195);
 }
 constexpr void markAudio(std::int64_t now){audioStarted=now;}
 constexpr bool ready(std::int64_t now) const {
  if(action==ActionCue::None||now<started||audioStarted<0)return false;
  const auto elapsed=now-started;
  const auto audioTail=AudioLengthMs(action)+45;
  if(now-audioStarted<audioTail)return false;
  const auto minimumAnimated=action==ActionCue::Ignite?1000:940;
  const auto watchdog=action==ActionCue::Ignite?1070:1005;
  return !waitForMarker||(marker&&elapsed>=minimumAnimated)||elapsed>=watchdog;
 }
};

constexpr float EventOpacity(std::int64_t remainingMs){
 constexpr float fadeMs=680.0f;
 const float x=std::clamp(static_cast<float>(remainingMs)/fadeMs,0.0f,1.0f);
 return x*x*(3.0f-2.0f*x);
}

inline constexpr std::int64_t kManualHudOffFadeMs=1700;
constexpr float ManualHudOffOpacity(std::int64_t remainingMs){
 const float x=std::clamp(static_cast<float>(remainingMs)/kManualHudOffFadeMs,0.0f,1.0f);
 return x*x*(3.0f-2.0f*x);
}
constexpr float FuelHudOpacity(Settings s,bool equipped,bool playable,bool lit,std::int64_t eventMs,std::int64_t offMs){
 if(!equipped||!playable||s.hudMode==Off)return 0.f;
 if(s.hudMode==Always)return 1.f;
 if(s.hudMode==WhileLit)return lit?1.f:ManualHudOffOpacity(offMs);
 if(s.hudMode!=EventOnly)return 0.f;
 return !lit&&offMs>0?ManualHudOffOpacity(offMs):EventOpacity(eventMs);
}
}
