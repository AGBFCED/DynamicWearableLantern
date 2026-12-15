#include "LiveArmOverlay.h"
#include <cassert>
#include <iostream>
#include <string_view>
using namespace dwl;
int main(){
 using namespace dwl::livearm;
 RE::NiNode right,left,body;
 const auto now=Clock::now();
 const M base={{{0,0,1},{0,1,0},{-1,0,0}}};
 assert(OverlayArm(base,0,MotionVerb::Ignite,0,0.f)==base);
 assert(OverlayArm(base,0,MotionVerb::Ignite,0,1.f)==base);
 assert(OverlayArm(base,0,MotionVerb::Ignite,0,.5f)!=base);
 for(int pos=0;pos<3;++pos)for(int verb=0;verb<4;++verb)for(int joint=0;joint<3;++joint)for(int j=0;j<=100;++j){
  const auto a=OverlayArm(base,pos,static_cast<MotionVerb>(verb),joint,j/100.f);
  for(int x=0;x<3;++x)for(int y=0;y<3;++y){
   float dot=0;for(int z=0;z<3;++z)dot+=a[x][z]*a[y][z];
   assert(std::abs(dot-(x==y?1.f:0.f))<.0001f);
  }
 }
 assert(!Begin(&body,0,MotionVerb::Ignite,now)); // fail silently until a valid rig/hook exists
 Gesture g{&body,{&right,nullptr,nullptr},now-std::chrono::milliseconds(490),0,MotionVerb::Ignite};
 current.store(std::make_shared<const Gesture>(g)); live=true;
 unsigned calls=0;WithGesture(&left,[&]{assert(left.local.rotate.entry[0][0]==1.f);++calls;});
 WithGesture(&body,[&]{assert(body.local.rotate.entry[0][0]==1.f);++calls;});
 WithGesture(&right,[&]{
  const auto change=right.local.rotate.entry[0][0];
  assert(std::abs(change-1.f)>.01f);
  WithGesture(&right,[&]{assert(right.local.rotate.entry[0][0]==change);++calls;});
 });
 assert(right.local.rotate.entry[0][0]==1.f&&inside==nullptr&&calls==3);
 Maintain(&body,true,now+std::chrono::seconds(1));assert(!Active()&&!current.load());
 g={&body,{&left,nullptr,nullptr},now-std::chrono::milliseconds(450),2,MotionVerb::Snuff};
 current.store(std::make_shared<const Gesture>(g));live=true;
 WithGesture(&right,[&]{assert(right.local.rotate.entry[0][0]==1.f);});
 WithGesture(&left,[&]{assert(std::abs(left.local.rotate.entry[0][0]-1.f)>.01f);});
 Maintain(&right,true,now);assert(!Active());
 std::cout<<"PASS: live left/right isolation, pass recursion guard, reversal-safe rotation, release/rig replacement.\n";
}
