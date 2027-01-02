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
 bool across=false;
};
// The right hand is occupied. A direct IK target on the rear hook sends
// the left forearm through the ribs. Keep its approach on the near face
// of the body and let the lantern round the hip to meet it.
inline Sample RightBelt(float t,float duration,int pos,V clip){
 const bool rear=pos==0;
 const float u=Ease((t-.485f)/.635f),v=1.f-u;
 const float rise=SmoothGesture((t-.485f)/.24f);
 const V outside{std::max(clip.x+5.f,rear?34.f:20.f),rear?5.f:21.f,clip.z};
 const V front{rear?17.f:9.f,33.f,clip.z+7.f};
 const V finish{-12.f,26.f,clip.z+11.f};
 V grip=clip*(v*v*v)+outside*(3.f*v*v*u)+front*(3.f*v*u*u)+finish*(u*u*u);
 grip.z+=rise*4.5f;
 const float across=SmoothGesture((t-.115f)/.345f);
 const V ready{-14.f,23.f,clip.z+12.f};
 const V receive{rear?14.f:11.f,18.f,clip.z+5.f};
 const auto waiting=ready+(receive-ready)*across+V{0,3.f,0}*(4.f*across*(1.f-across));
 const float match=SmoothGesture((t-(rear?.66f:.53f))/(rear?.225f:.24f));
 const auto lead=waiting+(grip-waiting)*match;
 const float relax=SmoothGesture((t-1.075f)/(duration-1.11f));
 const float weight=SmoothGesture((t-.01f)/.31f)*(1.f-relax);
 const float guide=SmoothGesture((t-.08f)/.30f)*(1.f-SmoothGesture((t-.965f)/.29f));
 return {grip,lead,weight,0.f,guide,.08f+.14f*across-.15f*rise,true};
}
// Search the safe portion of the reach with the actual upper arm and
// forearm lengths. Mirror the existing right-arm torso test for the left.
inline Reach LeftAcross(V shoulder,V goal,float a,float b){
 if(!(a>1.f&&b>1.f))return {};
 const auto mirror=[](V v){return V{-v.x,v.y,v.z};};
 const float side=-shoulder.x-.14f*a,front=std::max(0.f,shoulder.y)+.36f*a;
 const V start{shoulder.x-.08f*a,front+.53f*a,shoulder.z-.58f*a};
 goal.y=std::max(goal.y,front+.23f*a);
 const auto solve=[&](float w){
  const auto result=ReachGoal(shoulder,start+(goal-start)*w,{-1.f,1.30f,-.6f},a,b);
  const V elbow=shoulder+result.upper,wrist=elbow+result.lower;
  if(!ClearTorso(mirror(shoulder),mirror(elbow),side,front)||
     !ClearTorso(mirror(elbow),mirror(wrist),side,front))return Reach{};
  return result;
 };
 auto best=solve(1.f);
 if(Len(best.upper)>1.f)return best;
 best=solve(0.f);
 float lo=0.f,hi=1.f;
 for(int i=0;i<10;++i){
  const float mid=(lo+hi)*.5f;
  const auto test=solve(mid);
  if(Len(test.upper)>1.f){lo=mid;best=test;}else hi=mid;
 }
 return best;
}
// The two routes share a stationary contact window at the hook. Move out
// before crossing the body and ease back into the live game's hand pose.
inline Sample Route(bool take,int pos,float seconds,V clip,bool assist=true){
 const float duration=.001f*MotionMs(take?MotionVerb::Unhook:MotionVerb::Hang);
 const float t=take?seconds:duration-seconds;
 if(!assist&&(pos==0||pos==1))return RightBelt(t,duration,pos,clip);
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
 if(joint==2){
  const auto twist=HeldAxis(1,(take?-pose.roll:pose.roll)*(left?1.f:-1.f));
  return BlendArm(base,ToM(HeldMul(ArmRest(left,2),twist)),amount,ArmRest(left,2));
 }
 const float side=left?-1.f:1.f;
 const auto goal=(left?pose.lead:pose.grip)+V{side*2.6f,-2.8f,1.9f};
 const auto bones=left&&pose.across?LeftAcross(shoulder,goal,upper,lower):
    ReachGoal(shoulder,goal,{side,.55f,-.65f},upper,lower);
 const auto dir=joint==0?bones.upper:bones.lower;
 return Len(dir)>1.f?ArmAim(base,left,joint,limb,ToLocal(parent,Apply(root,dir)),amount):base;
}
}
}
