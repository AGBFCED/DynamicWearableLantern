#pragma once
#include <algorithm>
#include <cstdint>
#include "State.h"

namespace dwl {
enum class SwitchMode { Blocked, Normal, Combat };
// The caller checks playability (menus, death and loaded 3D) before
// reading equipment. Combat commits the light independently of the pose.
template<class Actor>
SwitchMode SwitchFor(Actor* player,int kind){
 if(!player||kind<0||kind>=2*kLanternKinds||player->IsOnMount()||player->IsSwimming())return SwitchMode::Blocked;
 return player->IsInCombat()?SwitchMode::Combat:SwitchMode::Normal;
}
enum class ActionCue : std::uint8_t { None, Ignite, Snuff, Refill };
constexpr std::int64_t AudioLengthMs(ActionCue action){
 return action==ActionCue::Ignite?390:action==ActionCue::Snuff?365:0;
}
struct LanternCue {
 ActionCue action{ActionCue::None};
 std::int64_t started=0;
 std::int64_t audioStarted=-1;
 bool waitForMarker=false;
 bool marker=false;
 bool immediate=false,keepLit=false;
 bool active() const {return action!=ActionCue::None;}
 constexpr void begin(ActionCue what,std::int64_t now,SwitchMode mode=SwitchMode::Normal){
  action=what;keepLit=false;started=now;audioStarted=-1;waitForMarker=false;marker=false;
  immediate=what!=ActionCue::Refill&&mode==SwitchMode::Combat;
 }
 constexpr void cancel(){*this={};}
 constexpr void updateMode(SwitchMode mode){
  if(action!=ActionCue::Refill&&mode==SwitchMode::Combat)immediate=true;
 }
 constexpr bool audioDue(std::int64_t now) const {
  if(action==ActionCue::None||action==ActionCue::Refill||audioStarted>=0||now<started)return false;
  return immediate||!waitForMarker||now-started>=(action==ActionCue::Ignite?350:310);
 }
 constexpr void markAudio(std::int64_t now){audioStarted=now;}
 constexpr bool ready(std::int64_t now) const {
  // Manual oil uses the ignition reach, with no ignition sound or light change.
  if(action==ActionCue::Refill)return now>=started&&now-started>=520;
  if(action==ActionCue::None||now<started||audioStarted<0)return false;
  if(immediate)return true;
  const auto elapsed=now-started;
  // Commit fuel and visibility as the reaching hand makes contact.
  // Let the return gesture and the one-shot sound finish independently.
  if(!waitForMarker)return now-audioStarted>=AudioLengthMs(action)+45;
  const auto contact=action==ActionCue::Ignite?520:470;
  return (marker&&elapsed>=contact)||elapsed>=contact+95;
 }
};

// A refill pressed while the lantern is being equipped or transferred
// may run once afterwards. Do not carry a request into a different item.
struct OilIntent {
 int item=-1;
 std::int64_t expires=0;
 constexpr void queue(int equipped,std::int64_t now){
  if(equipped>=0&&item<0){item=equipped;expires=now+3200;}
 }
 constexpr bool take(int equipped,std::int64_t now,bool free){
  if(item<0)return false;
  if(item!=equipped||now>=expires){*this={};return false;}
  if(!free)return false;
  *this={};return true;
 }
};
enum class OilCheck { Ready, Full, Disabled };
constexpr OilCheck ManualOil(const Session& s,bool fromKey){
 if(fromKey&&s.config.autoRefill)return OilCheck::Disabled;
 return FuelPercent(s.fuel,s.config)>=100?OilCheck::Full:OilCheck::Ready;
}
constexpr float EventOpacity(std::int64_t remainingMs){
 constexpr float fadeMs=680.0f;
 const float x=std::clamp(static_cast<float>(remainingMs)/fadeMs,0.0f,1.0f);
 return x*x*(3.0f-2.0f*x);
}

constexpr std::int64_t HudDisplayDurationMs(Settings s){return 1000LL*std::clamp(s.hudSeconds,1,30);}
constexpr float ManualHudOffOpacity(std::int64_t remainingMs,std::int64_t durationMs){
 if(remainingMs<=0||durationMs<=0)return 0.f;
 const float x=std::clamp(static_cast<float>(remainingMs)/durationMs,0.0f,1.0f);
 return x; // Manual OFF reaches zero at a constant rate set by HudSeconds.
}
constexpr float FuelHudOpacity(Settings s,bool equipped,bool playable,bool lit,std::int64_t eventMs,std::int64_t offMs,std::int64_t offDurationMs){
 if(!equipped||!playable||s.hudMode==Off)return 0.f;
 if(s.hudMode==Always)return 1.f;
 if(s.hudMode==WhileLit)return lit?1.f:ManualHudOffOpacity(offMs,offDurationMs);
 if(s.hudMode!=EventOnly)return 0.f;
 return !lit&&offMs>0?ManualHudOffOpacity(offMs,offDurationMs):EventOpacity(eventMs);
}
}
