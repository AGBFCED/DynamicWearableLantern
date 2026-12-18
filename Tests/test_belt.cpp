#include "ArmAccess.h"
#include "LanternArms.h"
#include "HeldLantern.h"
#include <cassert>
#include <iostream>
using namespace dwl;
enum class Weapon { kSheathed,kWantToDraw,kDrawing,kDrawn,kWantToSheathe,kSheathing };
int main(){
 using namespace std::chrono_literals;
 constexpr auto drawn=ArmWindow(Weapon::kDrawn,true,false);
 constexpr auto rest=ArmWindow(Weapon::kSheathed,true,false);
 static_assert(drawn.held&&!drawn.transition&&drawn.belt);
 static_assert(drawn.Allows(kHeldArmPosition)&&!drawn.Allows(kHeldActionPosition));
 static_assert(rest.held&&rest.belt&&!rest.transition);
 static_assert(ArmWindow(Weapon::kDrawn,true,true).belt);
 static_assert(!ArmWindow(Weapon::kDrawn,false,false).belt);
 static_assert(!ArmAccess{}.Allows(0)&&!ArmAccess{}.Allows(kHeldArmPosition));
 for(auto phase:{Weapon::kWantToDraw,Weapon::kDrawing,Weapon::kWantToSheathe,Weapon::kSheathing}){
  auto access=ArmWindow(phase,true,false);
  assert(access.transition&&access.belt&&access.held);
  BeltDelay delay;
  auto t=BeltDelay::Clock::time_point{}+2s;
  assert(delay.Wait(access.transition,t)&&delay.Wait(true,t+400ms));
  assert(!delay.Wait(drawn.transition,t+500ms));
  assert(delay.Wait(true,t+2s)&&delay.Wait(true,t+3199ms)&&!delay.Wait(true,t+3200ms));
 }
 const M base=ToM(Q{});
 int frames=0;
 for(int p=0;p<3;++p){
  assert(ArticulatedArm(p)==(p==2?LeftArmNames:RightArmNames));
  for(auto v:{MotionVerb::Equip,MotionVerb::Unequip,MotionVerb::Ignite,MotionVerb::Snuff}){
   bool moved=false;
   for(int ms=0;ms<=MotionMs(v);ms+=5){
    assert(drawn.Allows(p)&&rest.Allows(p));
    float t=float(ms)/MotionMs(v);
    for(int j=0;j<3;++j){
     const auto pose=BeltPose(base,p,v,j,t);
     for(auto row:pose)for(auto n:row)assert(std::isfinite(n));
     if(ms==0||ms==MotionMs(v))assert(pose==base);
     if(t>.4f&&t<.6f&&std::abs(ToQ(pose).w)<.99f)moved=true;
    }
    ++frames;
   }
   assert(moved);
  }
 }
 std::cout<<"PASS belt draw, transition, carry and compact toggle, 12 gestures, "<<frames<<" frames\n";
}
