#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace dwl {
enum class MotionVerb:int { Equip=0, Unequip, Ignite, Snuff, Unhook, Hang };
constexpr bool IsTransfer(MotionVerb v){return v==MotionVerb::Unhook||v==MotionVerb::Hang;}
constexpr int MotionMs(MotionVerb verb){
 switch(verb){
 case MotionVerb::Equip:return 1100;
 case MotionVerb::Unequip:return 1030;
 case MotionVerb::Ignite:return 1000;
 case MotionVerb::Snuff:return 940;
 case MotionVerb::Unhook:return 1500;
 case MotionVerb::Hang:return 1450;
 }
 return 0;
}
constexpr std::optional<MotionVerb> EquipmentGesture(int was,int now,bool initialized,bool observedEvent){
 if((!initialized&&!observedEvent)||was==now)return std::nullopt;
 return now>=0?std::optional(MotionVerb::Equip):was>=0?std::optional(MotionVerb::Unequip):std::nullopt;
}
inline float Ease(float t){
 const float x=std::clamp(t,0.0f,1.0f);return x*x*(3.0f-2.0f*x);
}
inline float SmoothGesture(float t){
 const float x=std::clamp(t,0.f,1.f);
 // The float polynomial can overshoot 1 slightly near the end of a blend.
 return std::clamp(x*x*x*(10.f+x*(-15.f+6.f*x)),0.f,1.f);
}
inline float SwitchEnvelope(float t){
 return SmoothGesture(t/.305f)*SmoothGesture((1.f-t)/.325f);
}
inline float ArmEnvelope(float t){
 return Ease(t/.24f)*Ease((1.0f-t)/.31f);
}
struct Q {float x{},y{},z{},w{1.0f};};
using M=std::array<std::array<float,3>,3>;
struct Pose {float t; Q joints[3];};
inline constexpr std::size_t kKeyCount=13;
#include "LanternArmKeys.inc"
inline Q Unit(Q q){
 const float l=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);
 if(l<.00001f)return {};
 return {q.x/l,q.y/l,q.z/l,q.w/l};
}
inline Q Nlerp(Q a,Q b,float t){
 const float s=(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w)<0.f?-1.f:1.f;
 return Unit({a.x+(s*b.x-a.x)*t,a.y+(s*b.y-a.y)*t,a.z+(s*b.z-a.z)*t,a.w+(s*b.w-a.w)*t});
}
inline Q ToQ(const M& m){
 const float tr=m[0][0]+m[1][1]+m[2][2];
 if(tr>0.f){const float f=std::sqrt(tr+1.f)*2.f;return Unit({(m[2][1]-m[1][2])/f,(m[0][2]-m[2][0])/f,(m[1][0]-m[0][1])/f,.25f*f});}
 if(m[0][0]>m[1][1]&&m[0][0]>m[2][2]){const float f=std::sqrt(1.f+m[0][0]-m[1][1]-m[2][2])*2.f;return Unit({.25f*f,(m[0][1]+m[1][0])/f,(m[0][2]+m[2][0])/f,(m[2][1]-m[1][2])/f});}
 if(m[1][1]>m[2][2]){const float f=std::sqrt(1.f+m[1][1]-m[0][0]-m[2][2])*2.f;return Unit({(m[0][1]+m[1][0])/f,.25f*f,(m[1][2]+m[2][1])/f,(m[0][2]-m[2][0])/f});}
 const float f=std::sqrt(1.f+m[2][2]-m[0][0]-m[1][1])*2.f;return Unit({(m[0][2]+m[2][0])/f,(m[1][2]+m[2][1])/f,.25f*f,(m[1][0]-m[0][1])/f});
}
inline M ToM(Q q){
 const auto [x,y,z,w]=q;
 return {{{1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)},
          {2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)},
          {2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)}}};
}
inline Q SampleArm(int position,MotionVerb verb,std::size_t j,float t){
 if(IsTransfer(verb)||j>=3)return {};
 const auto& keys=kLanternKeys[std::clamp(position,0,2)][static_cast<int>(verb)];
 std::size_t i=1;
 while(i<kKeyCount-1&&keys[i].t<t)++i;
 const auto& a=keys[i-1];const auto& b=keys[i];
 return Nlerp(a.joints[j],b.joints[j],std::clamp((t-a.t)/(b.t-a.t),0.f,1.f));
}
inline M OverlayArm(const M& live,int position,MotionVerb verb,std::size_t joint,float t){
 const auto amount=ArmEnvelope(t);
 if(amount<=0.f)return live;
 return ToM(Nlerp(ToQ(live),SampleArm(position,verb,joint,t),amount));
}
inline M BeltPose(const M& live,int position,MotionVerb verb,std::size_t joint,float t){
 if(t<=0.f||t>=1.f)return live;
 if(verb==MotionVerb::Ignite||verb==MotionVerb::Snuff)
  return ToM(Nlerp(ToQ(live),SampleArm(position,verb,joint,t),SwitchEnvelope(t)*.68f));
 return OverlayArm(live,position,verb,joint,t);
}
inline constexpr std::array<const char*,3> RightArmNames{"NPC R UpperArm [RUar]","NPC R Forearm [RLar]","NPC R Hand [RHnd]"};
inline constexpr std::array<const char*,3> LeftArmNames{"NPC L UpperArm [LUar]","NPC L Forearm [LLar]","NPC L Hand [LHnd]"};
constexpr const auto& ArticulatedArm(int position){return position==2?LeftArmNames:RightArmNames;}
}
