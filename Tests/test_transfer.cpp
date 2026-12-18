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
   assert(solo.right==0.f&&Len(solo.lead-solo.grip)<.001f);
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
 std::cout<<"Transfer OK: 14000 in-place mode changes, persistence, key conflicts, arm windows, "<<samples<<" motion samples\n";
}
