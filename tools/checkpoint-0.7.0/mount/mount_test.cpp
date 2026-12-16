#include <cassert>
#include <cmath>
#include <iostream>
namespace RE{
struct NiPoint3{float x=0,y=0,z=0;};
struct NiTransform {NiPoint3 translate; struct{float entry[3][3]={{1,0,0},{0,1,0},{0,0,1}};} rotate;float scale=1;};
}
namespace dwl {
inline RE::NiTransform MountPose(int pos){
 RE::NiTransform t;
 if(pos==0){t.translate={16.16366577f,-9.88244057f,6.40499878f};return t;}
 const float side=pos==1?1.f:-1.f;
 t.translate={side*11.47130f,7.0135045f,6.40499878f};
 const float a[3][3]={{.99601245f,-side*.00243796f,-side*.08918098f},{-side*.00243796f,.99850947f,-.05452478f},{side*.08918098f,.05452478f,.99452192f}};
 for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)t.rotate.entry[i][j]=a[i][j];
 return t;
}
inline bool ClosePoint(const RE::NiPoint3& a,const RE::NiPoint3& b,float max){
 const float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;
 return x*x+y*y+z*z<=max*max;
}
// Per-slot local yaw measured on the actual fixed loops. The new
// front-left model is already mirrored after re-equip. An old worn clone
// needs this extra yaw when moved live instead of loading a new NIF.
inline constexpr float kBakedHeading[3][3]={
 {0.99933484f,2.09676118f,-2.14234929f},  // Imperial
 {0.97663363f,2.07400199f,-2.16509836f},  // Nordic
 {1.02203736f,2.11955630f,-2.11955205f}   // Five racial models
};
inline float MoveHeading(int kind,int from,int to,float prior) {
 const auto& yaw=kBakedHeading[kind<2?kind:2];
 return prior+yaw[to]-yaw[from];
}
inline RE::NiTransform WithHeading(RE::NiTransform base,float yaw){
 const float c=std::cos(yaw),s=std::sin(yaw);
 for(unsigned i=0;i<3;++i){
  const float x=base.rotate.entry[i][0],y=base.rotate.entry[i][1];
  base.rotate.entry[i][0]=c*x+s*y;
  base.rotate.entry[i][1]=-s*x+c*y;
 }
 return base;
}
inline bool ReadHeading(const RE::NiTransform& actual,const RE::NiTransform& base,float& yaw){
 if(!ClosePoint(actual.translate,base.translate,.10f)||!(std::abs(actual.scale-base.scale)<.01f))return false;
 float c=0,s=0;
 for(unsigned i=0;i<3;++i){
  c+=base.rotate.entry[i][0]*actual.rotate.entry[i][0];
  s+=base.rotate.entry[i][1]*actual.rotate.entry[i][0];
 }
 if(!std::isfinite(c)||!std::isfinite(s)||std::abs(c*c+s*s-1.f)>.025f)return false;
 yaw=std::atan2(s,c);
 const auto expected=WithHeading(base,yaw);
 for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)
  if(!(std::abs(actual.rotate.entry[i][j]-expected.rotate.entry[i][j])<.014f))return false;
 return true;
}
}
using namespace dwl;
int main(){
 unsigned tests=0;
 for(int kind=0;kind<7;kind++)for(int baked=0;baked<3;baked++){
  auto cur=MountPose(baked);
  int prior=baked;
  // Sweep all ordered transitions and repeats on a held-in-memory clone.
  for(int cycle=0;cycle<20;cycle++)for(int to:{0,1,2,1,0,2,2,1}){
   float angle=0;
   assert(ReadHeading(cur,MountPose(prior),angle));
   cur=WithHeading(MountPose(to),MoveHeading(kind,prior,to,angle));
   float actual=0;
   assert(ReadHeading(cur,MountPose(to),actual));
   const auto h=kBakedHeading[kind<2?kind:2];
   const float wanted=h[to]-h[baked];
   assert(std::abs(std::sin(actual-wanted))<.00010f&&std::cos(actual-wanted)>.999f);
   if(to==baked)assert(std::abs(actual)<.00010f);
   if(prior!=to){float fail=0;assert(!ReadHeading(cur,MountPose(prior),fail));}
   prior=to; ++tests;
  }
 }
 float angle=0;auto bad=MountPose(2);bad.rotate.entry[2][2]=0;
 assert(!ReadHeading(bad,MountPose(2),angle));
 auto badScale=MountPose(1);badScale.scale=1.1f;
 assert(!ReadHeading(badScale,MountPose(1),angle));
 std::cout<<tests<<" mounted preview transitions in 7 families: path-independent slot heading, correct local yaw, bad pose rejection\n";
}
