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
// The graph remains live for the rest of the body. During equip and
// removal only the active arm fades to an absolute gesture, including roll.
inline M OverlayHeldArm(const M& base,std::size_t joint,MotionVerb verb,float t){
 if(joint>2||t<=0.f||t>=1.f)return base;
 const float wave=ArmEnvelope(t);
 const unsigned axis=joint==1?2u:1u;
 if(verb==MotionVerb::Unequip){
  constexpr float hold[]={.24f,.48f,-.14f},drop[]={-.16f,-.37f,.19f};
  const float arc=drop[joint]+(1.f-Ease(t))*hold[joint];
  return BlendArm(base,ToM(HeldMul(ArmRest(true,joint),HeldAxis(axis,arc))),wave,ArmRest(true,joint));
 }
 if(verb!=MotionVerb::Equip)return base;
 constexpr float raise[]={-.11f,-.31f,.14f};
 return BlendArm(base,ToM(HeldMul(ArmRest(true,joint),HeldAxis(axis,raise[joint]))),wave,ArmRest(true,joint));
}
}
