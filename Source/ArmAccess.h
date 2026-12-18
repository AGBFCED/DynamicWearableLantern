#pragma once
#include <chrono>
namespace dwl {
// Belt poses occupy slots 0..2. Held carry and held switch poses use 3 and 4.
struct ArmAccess {
 bool held{},belt{},transition{},compact{},visible{};
 constexpr int LightPose(bool hand,int beltSlot)const{return hand?(compact?5:4):beltSlot;}
 constexpr bool Cue(int pose)const{
  return visible&&((pose>=0&&pose<3)||pose==4||pose==5);
 }
 constexpr bool Allows(int pose)const{
  return pose>=0&&pose<3?belt:pose==5?compact:pose==6?belt:pose==3?held:pose==4&&held&&!compact;
 }
};
template<class WeaponState>
constexpr ArmAccess ArmWindow(WeaponState state,bool third,bool busy,bool combat=false){
 const bool sheathed=state==WeaponState::kSheathed;
 const bool steadyDraw=state==WeaponState::kDrawn;
 // Only the wrist rotation of the right-hand light gesture depends on
 // weapon activity. Carry, equipment and transfer remain available.
 return {third,third,third&&!steadyDraw&&!sheathed,third&&(!sheathed||busy||combat),third};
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
