#pragma once
#include "HeldLantern.h"
#include "HeldMotion.h"
#include "HeldPoseMath.h"
#include "LanternArms.h"
namespace dwl {
constexpr int Counterpart(int kind){
 return ValidPresentation(kind)?(IsHeldKind(kind)?HeldFamily(kind):kind+kLanternKinds):-1;
}
struct Transfer {
 int source=-1,position=0;
 std::int64_t start=0;
 bool changed=false;
 constexpr bool active()const{return ValidPresentation(source);}
 constexpr bool taking()const{return !IsHeldKind(source);}
 constexpr int target()const{return Counterpart(source);}
 constexpr int expected()const{return changed?target():source;}
 constexpr MotionVerb verb()const{return taking()?MotionVerb::Unhook:MotionVerb::Hang;}
 constexpr int contactMs()const{return taking()?450:MotionMs(verb())-450;}
 // In a two-handed pass, switch the underlying torch graph only when
 // the left arm is fully constrained at the rendezvous.
 constexpr bool torchWindow(std::int64_t now,bool assisted)const{
  if(!active()||!assisted||position==2)return true;
  const auto elapsed=now-start;
  return (taking()?elapsed:MotionMs(verb())-elapsed)>=860;
 }
 constexpr bool due(std::int64_t now)const{return active()&&!changed&&now-start>=contactMs();}
 constexpr bool done(std::int64_t now)const{return active()&&now-start>=MotionMs(verb());}
};
// The equipped form is immutable. Each old FormID remembers its own mode.
// A cleared bit preserves the default of old saves, including old hand items.
struct CarryModes {
 std::uint32_t flips{};
 constexpr int show(int item)const{
  if(!ValidPresentation(item))return -1;
  return (flips&(1u<<item))?Counterpart(item):item;
 }
 constexpr bool commit(int item,Transfer& t,std::int64_t now){
  if(!t.due(now)||show(item)!=t.source)return false;
  flips^=1u<<item;t.changed=true;return true;
 }
};
constexpr bool ShowBody(std::string_view name,bool hand){
 return name.starts_with("DWL_Held_")==hand;
}
namespace transferpose {
using namespace heldpose;
struct Sample {
 V grip,lead;
 float left,right,guide,roll;
};
// The two routes share a stationary contact window at the hook. Move out
// before crossing the body and ease back into the live game's hand pose.
inline Sample Route(bool take,int pos,float seconds,V clip,bool assist=true){
 const float duration=.001f*MotionMs(take?MotionVerb::Unhook:MotionVerb::Hang);
 const float t=take?seconds:duration-seconds;
 const float reach=SmoothGesture((t-.01f)/.39f);
 const float lift=SmoothGesture((t-.49f)/.24f);
 const float sweep=SmoothGesture((t-.57f)/.50f);
 const float release=SmoothGesture((t-.96f)/(duration-1.02f));
 const bool left=pos==2,paired=assist&&!left;
 const V meet{left?-14.f:-4.f,24.f,clip.z+14.f};
 const V arc=pos==0?V{15.f,9.f,2.f}:V{left?-3.f:5.f,4.f,2.f};
 const float curl=4.f*sweep*(1.f-sweep);
 const auto clear=clip+V{left?-1.5f:2.f,1.2f,4.6f}*lift;
 const auto grip=clear+(meet-clear)*sweep+arc*curl;
 const float receive=paired?SmoothGesture((t-.30f)/.53f):reach;
 const auto lead=paired?meet+(grip-meet)*SmoothGesture((sweep-.44f)/.46f):grip;
 const float roll=.10f+.17f*SmoothGesture((t-.19f)/.24f)-.15f*SmoothGesture((t-.58f)/.43f);
 return {grip,lead,receive*(1.f-release),paired?reach*(1.f-SmoothGesture((t-.99f)/.32f)):0.f,
         reach*(1.f-release),roll};
}
inline M Joint(const M& base,int joint,bool left,bool take,const Sample& pose,
               V shoulder,V limb,float upper,float lower,const M& root,const M& parent){
 const float amount=left?pose.left:pose.right;
 if(amount<=0.f||joint<0||joint>2)return base;
 if(joint==2)return ToM(HeldMul(ToQ(base),HeldAxis(1,(take?-pose.roll:pose.roll)*amount*(left?1.f:-1.f))));
 const float side=left?-1.f:1.f;
 const auto goal=(left?pose.lead:pose.grip)+V{side*2.6f,-2.8f,1.9f};
 const auto bones=ReachGoal(shoulder,goal,{side,.55f,-.65f},upper,lower);
 const auto dir=joint==0?bones.upper:bones.lower;
 return Len(dir)>1.f?Aim(base,limb,ToLocal(parent,Apply(root,dir)),amount*.98f):base;
}
}
}
