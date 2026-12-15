#pragma once
#include <algorithm>
#include <cstdint>

namespace dwl {
enum class ActionCue : std::uint8_t { None, Ignite, Snuff };
constexpr std::int64_t AudioLengthMs(ActionCue action){
 return action==ActionCue::Ignite?390:action==ActionCue::Snuff?365:0;
}
struct LanternCue {
 ActionCue action{ActionCue::None};
 std::int64_t started=0;
 bool waitForMarker=false;
 bool marker=false;
 bool active() const {return action!=ActionCue::None;}
 constexpr void begin(ActionCue what,std::int64_t now){
  action=what;started=now;waitForMarker=false;marker=false;
 }
 constexpr void cancel(){action=ActionCue::None;marker=false;waitForMarker=false;}
 constexpr bool ready(std::int64_t now) const {
  if(action==ActionCue::None||now<started)return false;
  const auto elapsed=now-started;
  const auto audioTail=AudioLengthMs(action)+45;
  if(elapsed<audioTail)return false;
  return !waitForMarker||marker||elapsed>=1250;
 }
};

constexpr float EventOpacity(std::int64_t remainingMs){
 constexpr float fadeMs=680.0f;
 const float x=std::clamp(static_cast<float>(remainingMs)/fadeMs,0.0f,1.0f);
 return x*x*(3.0f-2.0f*x);
}
}
