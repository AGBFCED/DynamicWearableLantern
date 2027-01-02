#pragma once
#include "LanternArms.h"
namespace dwl::heldpose {
struct V {
 float x{},y{},z{};
 V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
 V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
 V operator*(float a)const{return {x*a,y*a,z*a};}
};
inline float Dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline float Len(V a){return std::sqrt(Dot(a,a));}
inline V UnitV(V a){const float l=Len(a);return l>.0001f&&std::isfinite(l)?a*(1.f/l):V{};}
inline V Cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline V Apply(const M& r,V a){return {Dot({r[0][0],r[0][1],r[0][2]},a),
 Dot({r[1][0],r[1][1],r[1][2]},a),Dot({r[2][0],r[2][1],r[2][2]},a)};}
inline V ToLocal(const M& r,V a){return {Dot({r[0][0],r[1][0],r[2][0]},a),
 Dot({r[0][1],r[1][1],r[2][1]},a),Dot({r[0][2],r[1][2],r[2][2]},a)};}
inline Q Multiply(Q a,Q b){
 return Unit({a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,
 a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z});
}
inline M Aim(const M& base,V limb,V target,float strength){
 if(!(strength>0.f))return base;
 const auto a=UnitV(Apply(base,limb)),b=UnitV(target);
 if(Dot(a,a)<.5f||Dot(b,b)<.5f)return base;
 const float d=std::clamp(Dot(a,b),-1.f,1.f);
 auto c=Cross(a,b);
 Q q{};
 if(d<-.999f){
  c=UnitV(Cross(a,std::abs(a.z)<.8f?V{0,0,1}:V{0,1,0}));
  q={c.x,c.y,c.z,0};
 }else q=Unit({c.x,c.y,c.z,1.f+d});
 return ToM(Multiply(Nlerp({},q,std::clamp(strength,0.f,1.f)),ToQ(base)));
}
// Aim determines the direction of a bone, but leaves the twist of its
// input untouched. Solve on the authored frame; blend into that answer
// only once so that idle pronation cannot leak through the IK constraint.
inline M ArmAim(const M& base,bool left,int joint,V limb,V target,float weight){
 if(!(weight>0.f)||joint<0||joint>1||!(Len(limb)>.0001f&&Len(target)>.0001f))return base;
 const auto rest=ToM(ArmRest(left,joint));
 return BlendArm(base,Aim(rest,limb,target,1.f),weight,ArmRest(left,joint));
}
struct Reach{V upper,lower;};
inline Reach ReachGoal(V shoulder,V target,V pole,float a,float b){
 if(!(a>1.f&&b>1.f))return {};
 const V ray=target-shoulder,n=UnitV(ray);
 if(Dot(n,n)<.5f)return {};
 const float d=std::clamp(Len(ray),std::abs(a-b)+.3f,a+b-.3f);
 const float x=(a*a-b*b+d*d)/(2.f*d);
 auto bend=UnitV(pole-n*Dot(pole,n));
 if(Dot(bend,bend)<.5f)bend=UnitV(Cross(n,std::abs(n.z)<.8f?V{0,0,1}:V{0,1,0}));
 const auto elbow=n*x+bend*std::sqrt(std::max(a*a-x*x,0.f));
 return {elbow,n*d-elbow};
}
// Refuse any intersection with the closed actor-space chest corner.
inline bool ClearTorso(V p,V q,float side,float front){
 float lo=0.f,hi=1.f;
 const auto clip=[&](float a,float b,float edge){
  const float d=b-a;
  if(std::abs(d)<1e-5f)return a<=edge;
  const float t=(edge-a)/d;
  if(d>0.f)hi=std::min(hi,t);else lo=std::max(lo,t);
  return lo<=hi;
 };
 return !clip(p.x,q.x,side)||!clip(p.y,q.y,front);
}
struct Route{Reach bones{};float side{},front{};};
inline Route FrontRoute(V shoulder,V left,V flame,float a,float b,float t,bool snuff){
 if(!(a>1.f&&b>1.f&&shoulder.x-left.x>a*.3f))return {};
 const float side=shoulder.x-a*.075f,front=std::max(shoulder.y,left.y)+a*.26f;
 // Take a curved route to the near edge of the case. Keep the hand outside the fire.
 const V approach{shoulder.x+a*.13f,front+a*.48f,shoulder.z-a*.71f};
 const float engage=SmoothGesture((t-.32f)/.19f)*SmoothGesture((.69f-t)/.15f);
 const float across=SmoothGesture((t-.105f)/.39f)*SmoothGesture((.935f-t)/.36f);
 const float withdraw=SmoothGesture((t-.54f)/.35f);
 const V goal{flame.x+(.285f+(snuff?-.038f:.012f)*engage)*a,
    std::max(flame.y-.045f*a,front+a*.21f),
    flame.z+(.16f+(snuff?-.054f:.043f)*engage)*a};
 const V arc{.045f*a,a*(.135f+.038f*withdraw),a*(.092f-.16f*withdraw)};
 const auto test=[&](float f){
  const auto reach=ReachGoal(shoulder,approach+(goal-approach)*(across*f)+arc*(4.f*(across*f)*(1.f-across*f)),{.85f,1.f,-.35f},a,b);
  const auto elbow=shoulder+reach.upper,wrist=elbow+reach.lower;
  if(Len(reach.upper)>1.f&&ClearTorso(shoulder,elbow,side,front)&&ClearTorso(elbow,wrist,side,front))
   return reach;
  return Reach{};
 };
 // Keep the safe contiguous part of the approach path. Refine a blocked
 // boundary rather than jumping between coarse reach percentages.
 auto best=test(0.f);
 if(Len(best.upper)<1.f)return {};
 for(unsigned i=1;i<=5;++i){
  float hi=i*.2f,lo=(i-1)*.2f;
  auto trial=test(hi);
  if(Len(trial.upper)>1.f){best=trial;continue;}
  for(unsigned j=0;j<7;++j){
   const float mid=(lo+hi)*.5f;
   trial=test(mid);
   if(Len(trial.upper)>1.f){lo=mid;best=trial;}else hi=mid;
  }
  break;
 }
 return {best,side,front};
}

// Actor-local, blended against the live walking pose rather than a fixed skeleton rotation.
inline V CarryAxis(int joint,float accent,float settle){
 return joint==0?V{-.145f+.075f*accent,.337f+.01f*accent,-.930f}:
   V{.132f+.173f*accent,.936f-.070f*accent,.322f+.140f*accent+.044f*settle};
}
inline float CarryLift(float t){
 return SmoothGesture((t-.035f)/.365f)*SmoothGesture((.93f-t)/.365f);
}
inline float WristTurn(float t,bool snuff){
 const float reach=SmoothGesture((t-.2f)/.23f)*SmoothGesture((.855f-t)/.26f);
 const float turn=SmoothGesture((t-.37f)/.15f)*SmoothGesture((.715f-t)/.15f);
 return (snuff?-.044f:.052f)*reach+(snuff?-.113f:.088f)*turn;
}
struct PinchFit{V point{};float gap{-1.f};};
inline PinchFit FindPinch(V indexA,V indexB,V thumbA,V thumbB){
 const auto u=indexB-indexA,v=thumbB-thumbA,w=indexA-thumbA;
 const float a=Dot(u,u),e=Dot(v,v),b=Dot(u,v),c=Dot(u,w),f=Dot(v,w),det=a*e-b*b;
 if(!(a>.04f&&e>.04f))return {};
 float s=det>a*e*1e-5f?std::clamp((b*f-c*e)/det,0.f,1.f):.5f;
 float t=(b*s+f)/e;
 if(t<0.f){t=0.f;s=std::clamp(-c/a,0.f,1.f);}
 else if(t>1.f){t=1.f;s=std::clamp((b-c)/a,0.f,1.f);}
 const auto p=indexA+u*s,q=thumbA+v*t;
 const float gap=Len(p-q);
 return std::isfinite(gap)?PinchFit{(p+q)*.5f,gap}:PinchFit{};
}
struct GripPose{ M rotation{};V translation{};bool valid{};};
inline GripPose FitCrown(V parentOrigin,const M& parent,float parentScale,float gripScale,V worldPalm,V worldCross){
 worldCross.z=0;
 const auto x=UnitV(worldCross),y=V{0,0,1},z=UnitV(Cross(x,y));
 if(Dot(x,x)<.5f||Dot(z,z)<.5f||!(parentScale>.25f&&parentScale<4.f&&gripScale>.25f&&gripScale<4.f))return {};
 const auto a=ToLocal(parent,x),b=ToLocal(parent,y),c=ToLocal(parent,z);
 const M r{{{{a.x,b.x,c.x}},{{a.y,b.y,c.y}},{{a.z,b.z,c.z}}}};
 const auto palm=ToLocal(parent,worldPalm-parentOrigin)*(1.f/parentScale);
 const auto trans=palm-Apply(r,V{4.f,3.40f,2.f}*gripScale);
 return {r,trans,std::isfinite(Len(trans))};
}
}
