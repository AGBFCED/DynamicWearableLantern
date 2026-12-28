#include "Transfer.h"
#include "ArmAccess.h"
#include <cassert>
#include <iostream>
using namespace dwl;
using namespace dwl::heldpose;
enum class Weapon { kSheathed,kDrawing,kDrawn,kSheathing };
int main(){
 Settings s{};
 assert(s.hotkey==38&&s.transferKey==37);
 assert(!BindKey(s,Binding::Light,37)&&!BindKey(s,Binding::Transfer,38)&&!BindKey(s,Binding::Transfer,1));
 assert(BindKey(s,Binding::Transfer,35)&&BindKey(s,Binding::Light,37));
 s.transferKey=s.hotkey;
 assert(Normalize(s).transferKey==38);
 for(bool combat:{false,true})for(bool busy:{false,true})for(bool third:{false,true})
 for(auto state:{Weapon::kSheathed,Weapon::kDrawing,Weapon::kDrawn,Weapon::kSheathing}){
  auto a=ArmWindow(state,third,busy,combat);
  bool ok=third&&!busy&&(state==Weapon::kSheathed||state==Weapon::kDrawn);
  assert(a.Allows(kTransferPosition)==third);
  for(int i=0;i<3;++i)assert(a.Allows(i)==third);
  assert(a.Allows(kQuickPosition)==(third&&(!ok||combat||state==Weapon::kDrawn)));
  assert(a.Allows(kHeldActionPosition)==(ok&&!combat&&state==Weapon::kSheathed));
 }
 for(int item=0;item<2*kLanternKinds;item++){
  CarryModes modes;
  Session state;state.lit=true;state.fuel=11000;state.config.position=2;
  for(int n=0;n<1000;n++){
   auto before=modes.show(item);
   Transfer t{before,2,500,false};
   assert(!modes.commit(item,t,500+t.contactMs()-1));
   assert(!modes.commit((item+1)%14,t,500+t.contactMs()));
   assert(modes.commit(item,t,500+t.contactMs()));
   assert(!modes.commit(item,t,500+t.contactMs()+20));
   CarryModes reloaded{modes.flips};
   assert(reloaded.show(item)==Counterpart(before)&&HeldFamily(before)==HeldFamily(item));
   assert(state.lit&&state.fuel==11000&&state.config.position==2);
   assert(ShowBody("DWL_Test_BeltClip",IsHeldKind(t.target()))!=ShowBody("DWL_Held_ForgedGrip",IsHeldKind(t.target())));
  }
  assert(modes.flips==0);
 }
 assert(Counterpart(-1)==-1&&Counterpart(2*kLanternKinds)==-1);
 int samples=0;
 const M I=ToM(Q{0,0,0,1});
 for(int k=0;k<2*kLanternKinds;++k)for(int pos=0;pos<3;++pos){
  Transfer t{k,pos,500,false};
  assert(Counterpart(t.target())==k&&HeldFamily(k)==HeldFamily(t.target()));
  assert(!t.due(499+t.contactMs())&&t.due(500+t.contactMs()));
  t.changed=true;
  assert(!t.due(501+t.contactMs())&&t.expected()==t.target());
  V clip{pos==2?-19.f:19.f,pos==0?-9.f:9.f,60.f},prev{};
  int length=MotionMs(t.verb());
  assert(t.done(length+500)&&!t.done(length+499));
  for(int ms=0;ms<=length;++ms){
   auto p=transferpose::Route(t.taking(),pos,ms*.001f,clip);
   const auto solo=transferpose::Route(t.taking(),pos,ms*.001f,clip,false);
   assert(solo.right==0.f&&solo.across==(pos!=2));
   if(pos==2)assert(Len(solo.lead-solo.grip)<.001f);
   else assert(solo.lead.y>13.f);
   if(std::abs(ms-t.contactMs())<=35)assert(Len(solo.grip-clip)<.001f&&solo.guide>.999f);
   if(std::abs(ms-t.contactMs())<=35){
    assert(Len(p.grip-clip)<.001f&&p.guide>.999f);
    assert(solo.left>.999f);
    if(pos!=2)assert(p.right>.999f&&Len(p.lead-p.grip)>10.f);
   }
   if(!ms||ms==length)assert(t.torchWindow(ms+500,true)==(pos==2||(t.taking()?ms==length:!ms)));
   if(pos!=2&&(t.taking()?ms:length-ms)==860)assert(p.left>.999f&&p.guide>.999f);
   if(ms==t.contactMs())assert(Len(p.grip-clip)<.02f&&p.guide>.99f);
   if(ms)assert(Len(p.grip-prev)<.6f);
   prev=p.grip;
   if(!ms||ms==length)assert(p.left+p.right+p.guide<.001f);
   if(pos==2)assert(p.right==0.f);
   for(float v:{p.left,p.right,p.guide})assert(v>=0.f&&v<=1.f);
   for(bool left:{false,true})for(int j=0;j<3;++j){
    M rot=transferpose::Joint(I,j,left,t.taking(),p,{left?-15.f:15.f,0,100},{0,0,-1},23,22,I,I);
    for(auto v:{V{1,0,0},V{0,1,0},V{0,0,1}})assert(std::abs(Len(Apply(rot,v))-1.f)<.001f);
   }
   ++samples;
  }
 }
 // Sample each direction with the installed rear hook, the other right
 // mount and pelvis sway. The right weapon arm must remain untouched.
 int safety=0;
 float worstStep=0.f,minRadius=100.f;
 for(int pos:{0,1})for(bool take:{false,true})for(float a:{19.f,22.f,25.f,28.f})
 for(float b:{18.f,21.f,25.f})for(float offset:{-3.f,0.f,3.f}){
  const float duration=MotionMs(take?MotionVerb::Unhook:MotionVerb::Hang)*.001f;
  const V shoulder{-14.f+offset*.42f,offset,100.f};
  const V clip=pos==0?V{16.16f,-9.88f+offset,67.f}:V{11.47f,7.f+offset,67.f};
  V prevElbow{},prevWrist{},prevGrip{};
  for(int ms=0;ms<=int(duration*1000.f);++ms){
   const float t=ms*.001f;
   const auto pose=transferpose::Route(take,pos,t,clip,false);
   assert(pose.right==0.f);
   const auto reach=transferpose::LeftAcross(shoulder,pose.lead+V{-2.6f,-2.8f,1.9f},a,b);
   const auto elbow=shoulder+reach.upper,wrist=elbow+reach.lower;
   assert(std::abs(Len(reach.upper)-a)<.001f&&std::abs(Len(reach.lower)-b)<.001f);
   const auto mirror=[](V p){return V{-p.x,p.y,p.z};};
   const float side=-shoulder.x-.14f*a,front=std::max(0.f,shoulder.y)+a*.36f;
   assert(ClearTorso(mirror(shoulder),mirror(elbow),side,front));
   assert(ClearTorso(mirror(elbow),mirror(wrist),side,front));
   // Also evaluate the actual two local rotations with the parent
   // rotation applied to the forearm, not just the requested IK targets.
   const V down{0,0,-1};
   const auto upper=transferpose::Joint(I,0,true,take,pose,shoulder,down,a,b,I,I);
   const auto lower=transferpose::Joint(I,1,true,take,pose,shoulder,down,a,b,I,upper);
   const V posedElbow=shoulder+Apply(upper,down)*a;
   const V posedWrist=posedElbow+Apply(upper,Apply(lower,down))*b;
   if(!ClearTorso(mirror(shoulder),mirror(posedElbow),side-1.f,front-1.f)||
      !ClearTorso(mirror(posedElbow),mirror(posedWrist),side-1.f,front-1.f)){
    std::cerr<<"overlap "<<pos<<" "<<take<<" "<<a<<" "<<b<<" "<<offset<<" "<<t<<std::endl;
    return 1;
   }
   if(ms>0){
    worstStep=std::max({worstStep,Len(elbow-prevElbow),Len(wrist-prevWrist),Len(pose.grip-prevGrip)});
   }
   if(pos==0){
    const float radius=Len({pose.grip.x,pose.grip.y,0.f});
    minRadius=std::min(minRadius,radius);
    assert(radius>=17.f);
   }
   if(std::abs((take?t:duration-t)-.45f)<.034f)
    assert(Len(pose.grip-clip)<.001f&&pose.guide>.999f);
   prevElbow=elbow;prevWrist=wrist;prevGrip=pose.grip;
   ++safety;
  }
 }
 std::cout<<"Drawn safety samples="<<safety<<" rear min radius="<<minRadius<<" max step/ms="<<worstStep<<std::endl;
 assert(worstStep<.5f);
 std::cout<<"Transfer OK: 14000 in-place mode changes, persistence, key conflicts, arm windows, "<<samples<<" motion samples\n";
}
