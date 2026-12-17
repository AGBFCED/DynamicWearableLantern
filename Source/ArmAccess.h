#pragma once
#include <chrono>
namespace dwl {
// Belt poses occupy slots 0..2. Held carry and held switch poses use 3 and 4.
struct ArmAccess {
 bool held{},belt{},transition{};
 constexpr bool Allows(int pose)const{
  return pose>=0&&pose<3?belt:(pose==3||pose==4)&&held;
 }
};
template<class WeaponState>
constexpr ArmAccess ArmWindow(WeaponState state,bool third,bool busy){
 const bool sheathed=state==WeaponState::kSheathed;
 const bool steadyDraw=state==WeaponState::kDrawn;
 const bool drawn=steadyDraw||state==WeaponState::kWantToSheathe||state==WeaponState::kSheathing;
 // Preserve the held lantern's wrist-only path when a weapon is out.
 return {!drawn,sheathed||(third&&steadyDraw&&!busy),third&&!steadyDraw&&!sheathed};
}
// A toggle pressed during the weapon transition can wait for the first
// stable pose. Fall back to the light cue alone if the animation stalls.
struct BeltDelay {
 using Clock=std::chrono::steady_clock;
 Clock::time_point until{};
 bool Wait(bool transition,Clock::time_point now){
  if(!transition){until={};return false;}
  if(until==Clock::time_point{})until=now+std::chrono::milliseconds(1200);
  if(now<until)return true;
  until={};return false;
 }
};
}
