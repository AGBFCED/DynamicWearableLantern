#pragma once
#include "LanternArms.h"
namespace dwl {
inline Q HeldAxis(unsigned axis,float angle){
 Q q{};q.w=std::cos(angle*.5f);
 const float v=std::sin(angle*.5f);
 if(axis==0)q.x=v;else if(axis==1)q.y=v;else q.z=v;
 return q;
}
inline Q HeldMul(Q p,Q q){
 return Unit({p.w*q.x+p.x*q.w+p.y*q.z-p.z*q.y,
  p.w*q.y-p.x*q.z+p.y*q.w+p.z*q.x,
  p.w*q.z+p.x*q.y-p.y*q.x+p.z*q.w,
  p.w*q.w-p.x*q.x-p.y*q.y-p.z*q.z});
}
// Small additive left-arm arc; it never replaces locomotion or writes the
// right-arm chain. Neutral endpoints release the underlying animation.
inline M OverlayHeldArm(const M& base,std::size_t joint,MotionVerb verb,float t,bool held){
 if(joint>2)return base;
 const float hold[3]={.24f,.48f,-.14f};
 const float motion[4][3]={{-.11f,-.31f,.14f},{-.16f,-.37f,.19f},
  {.09f,.31f,-.20f},{.12f,.23f,.22f}};
 const float wave=ArmEnvelope(t);
 const float keep=held?(verb==MotionVerb::Equip?Ease(t/.65f):1.f):0.f;
 const float linger=(!held&&verb==MotionVerb::Unequip&&t>0.f&&t<1.f)?(1.f-Ease(t)):0.f;
 const unsigned v=static_cast<unsigned>(verb);
 const float turn=(keep+linger)*hold[joint]+(v<4?motion[v][joint]*wave:0.f);
 if(std::abs(turn)<.0001f)return base;
 return ToM(HeldMul(ToQ(base),HeldAxis(joint==1?2u:1u,turn)));
}
}
