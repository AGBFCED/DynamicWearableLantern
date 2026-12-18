#define DWL_HOST_TEST
#include "LiveArmOverlay.h"
#include "UnifiedRig.h"
#include <cassert>
#include <iostream>
using namespace dwl;
using namespace dwl::livearm;
enum class Weapon{kSheathed,kDrawing,kDrawn,kSheathing};
float change(const RE::Matrix& m){
 float total=0;
 for(int a=0;a<3;a++)for(int b=0;b<3;b++)total+=std::abs(m.entry[a][b]-(a==b?1.f:0.f));
 return total;
}
int main(){
 RE::NiNode root,left[3],right[3];
 RE::NiNode clone;
 RE::BSGeometry belt,hand,waistFlame,palmFlame;
 belt.name="DWL_Test_BeltClip";hand.name="DWL_Held_ForgedGrip";
 waistFlame.name="DWL_Iron_EmbeddedFlame056";palmFlame.name="DWL_Held_EmbeddedFlame";
 clone.AttachChild(&belt,false);clone.AttachChild(&waistFlame,false);
 assert(!DualRig(&clone));
 clone.AttachChild(&hand,false);clone.AttachChild(&palmFlame,false);
 assert(DualRig(&clone));
 CarryModes mode;
 for(int i=0;i<100;++i){
  Transfer t{mode.show(0),0,0,false};
  assert(mode.commit(0,t,t.contactMs()));
  for(bool lit:{true,false}){
   const bool held=IsHeldKind(mode.show(0));
   ShowRig(&clone,held,lit);
   assert(belt.culled==held&&hand.culled!=held);
   assert(palmFlame.culled==(!held||!lit)&&waistFlame.culled==(held||!lit));
  }
 }
 for(auto* arm:{left,right}){
  for(int j=0;j<3;j++){
   arm[j].name=(arm==left?LeftArmNames:RightArmNames)[j];
   arm[j].local.translate=j?RE::NiPoint3{0,0,-21}:RE::NiPoint3{arm==left?-14.f:14.f,0,100};
   (j?arm+j-1:&root)->AttachChild(&arm[j],false);
  }
 }
 using namespace std::chrono_literals;
 RE::NiUpdateData data{};
 int cases=0;
 for(auto w:{Weapon::kSheathed,Weapon::kDrawing,Weapon::kDrawn,Weapon::kSheathing})
 for(bool combat:{false,true})for(bool busy:{false,true})for(int k=0;k<4;k++)
 for(auto v:{MotionVerb::Ignite,MotionVerb::Snuff}){
  root.Update(data);
  auto a=ArmWindow(w,true,busy,combat);
  auto now=Clock::now();
  auto pose=a.LightPose(k==3,k);
  assert(a.Cue(pose));
  SetHold(&root,k==3,nullptr,nullptr,false);
  assert(Begin(&root,pose,v,now-480ms));
  Maintain(&root,a,now);
  assert(Active());
  auto arm=pose==2?left:right;
  if(k==3){
   assert(current.load()->chain[0]==&right[0]);
   SetHold(&root,true,nullptr,nullptr,true);
   root.Update(data);
  }
  Pulse(&root);
  assert(change(arm[2].world.rotate)>.005f);
  if(k==3)assert(change(left[2].world.rotate)==0.f);
  for(auto* chain:{left,right})for(int j=0;j<3;++j)assert(change(chain[j].local.rotate)==0);
  Maintain(&root,a,now+1100ms);
  assert(!Active());
  ++cases;
 }
 SetHold(nullptr,false);
 for(int p=0;p<3;p++)for(int item:{0,7}){
  root.Update(data);
  Transfer t{item,p,0,false};
  auto now=Clock::now();
  assert(BeginTransfer(&root,t,now-600ms,{p==2?-12.f:12.f,7,65}));
  Maintain(&root,ArmWindow(Weapon::kSheathed,true,false),now);
  Pulse(&root);
  assert(change(left[2].world.rotate)>.005f);
  if(p!=2)assert(change(right[2].world.rotate)>.005f);
  Cancel();
 }
 for(int p=0;p<3;++p)for(int source:{0,7}){
  SetHold(&root,true,nullptr,nullptr,true);
  root.Update(data);Pulse(&root);
  assert(change(left[2].world.rotate)==0);
  auto now=Clock::now();
  Transfer t{source,p,0,false};
  assert(BeginTransfer(&root,t,now-620ms,{12,7,65},false));
  RefreshSocket(&root,{13,7,66},false);
  assert(current.load()->clip.x==13.f);
  RefreshSocket(&root,{150,17,56},false);
  assert(current.load()->clip.x==13.f);
  root.Update(data);Pulse(&root);
  assert(change(left[2].world.rotate)>.005f&&change(right[2].world.rotate)==0);
  Cancel();root.Update(data);Pulse(&root);
  assert(change(left[2].world.rotate)==0);
  SetHold(nullptr,false);
 }
 int cycles=0;
 for(auto w:{Weapon::kSheathed,Weapon::kDrawing,Weapon::kDrawn,Weapon::kSheathing})
 for(bool combat:{false,true})for(bool busy:{false,true})for(int p=0;p<3;++p){
  auto a=ArmWindow(w,true,busy,combat);
  auto play=[&](int pose,MotionVerb v){
   root.Update(data);
   auto now=Clock::now();
   assert(a.Allows(pose)&&Begin(&root,pose,v,now-490ms));
   Maintain(&root,a,now);assert(Active());
   Pulse(&root);
   auto arm=(pose==2||pose==3)?left:right;
   assert(change(arm[2].world.rotate)>.005f);
   Maintain(&root,a,now+1500ms);assert(!Active());
  };
  play(p,MotionVerb::Equip);
  CarryModes modes;
  for(int item:{0,7}){
   Transfer t{item,p,0,false};
   auto now=Clock::now();
   assert(a.Allows(kTransferPosition));
   assert(BeginTransfer(&root,t,now-600ms,{p==2?-12.f:12.f,7,65}));
   Maintain(&root,a,now);assert(Active());
   root.Update(data);Pulse(&root);
   assert(change(left[2].world.rotate)>.005f);
   assert(modes.commit(0,t,t.contactMs()));
   SetHold(&root,IsHeldKind(modes.show(0))&&a.held);
   Maintain(&root,a,now+1600ms);assert(!Active());
   if(item==0){
    auto currentHold=holdPose.load();assert(currentHold&&!currentHold->wristOnly);
    auto aged=*currentHold;aged.start-=2s;
    holdPose.store(std::make_shared<const Gesture>(aged));
    for(int i=0;i<10;i++){
     root.Update(data);
     SetHold(&root,true);
     Pulse(&root);
     assert(change(left[1].world.rotate)>.01f);
     assert(change(left[1].local.rotate)==0);
    }
    play(kHeldArmPosition,MotionVerb::Equip);
    assert(holdLive.load());
   }else{
    root.Update(data);Pulse(&root);
    assert(!holdLive.load()&&change(left[1].world.rotate)==0);
   }
  }
  play(kHeldArmPosition,MotionVerb::Unequip);
  play(p,MotionVerb::Unequip);
  ++cycles;
 }
 std::cout<<"PASS "<<cycles<<" equip -> unhook -> hold -> hang -> unequip cycles, ";
 std::cout<<"PASS "<<cases<<" toggle overlays on mock skeleton and 6 transfer poses\n";
}
