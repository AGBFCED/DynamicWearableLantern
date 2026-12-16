#include "HeldMotion.h"
#include "HeldLantern.h"
#include "HudSkins.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace dwl;
int main(){
 for(int family=0;family<7;family++){
  const auto held=family+kLanternKinds;
  assert(IsHeldKind(held)&&HeldFamily(held)==family&&PresentationRig(held)==2);
  assert(PresentationArmor(held)==0x830u+family&&PresentationAddon(held)==0x838u+family);
  assert(PresentationArmor(family)==lanternFamilies[family].armor);
 }
 assert(!ValidPresentation(-1)&&!ValidPresentation(14));
 M identity={{{1,0,0},{0,1,0},{0,0,1}}};
 for(auto verb:{MotionVerb::Equip,MotionVerb::Unequip,MotionVerb::Ignite,MotionVerb::Snuff})for(unsigned j=0;j<3;j++){
  assert(OverlayHeldArm(identity,j,verb,0,false)==identity);
  assert(OverlayHeldArm(identity,j,verb,1,false)==identity);
  assert(OverlayHeldArm(identity,j,verb,.5,true)!=identity);
  for(int i=0;i<=100;i++){
   const auto pose=OverlayHeldArm(identity,j,verb,i*.01f,true);
   for(int k=0;k<3;k++){
    float q=0;for(float x:pose[k]){assert(std::isfinite(x));q+=x*x;}
    assert(std::abs(q-1)<.0001f);
   }
  }
 }
 Session s;s.fuel=400;s.lit=true;
 Settings settings=s.config; settings.hudStyle=NordicHud;settings.hudScale=57;settings.hudLabel=false;
 s.Change(settings); assert(s.fuel==400&&s.lit);
 std::cout<<"Seven held forms, neutral left-arm transitions, bounded orthonormal motion, and shared fuel unchanged by HUD settings passed.\n";
}
