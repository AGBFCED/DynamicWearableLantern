#pragma once
#include <RE/Skyrim.h>
#include <string_view>

#include <cmath>
#include <chrono>
#include <algorithm>
#include <utility>
namespace dwl::hinge {
using Clock=std::chrono::steady_clock;
using Rotation=decltype(RE::NiTransform{}.rotate);
struct Reading{
 Rotation rotation{};
 float angle=-1.f;
};
inline Reading Read(const RE::NiTransform& base,const RE::NiTransform& body){
 Reading out;
 const auto m=base.rotate.Transpose()*body.rotate;
 const auto& r=m.entry;
 for(const auto& row:r)for(float f:row)if(!std::isfinite(f))return {};
 const auto id=m.Transpose()*m;
 for(int i=0;i<3;++i)for(int j=0;j<3;++j)
  if(std::abs(id.entry[i][j]-(i==j?1.f:0.f))>.025f)return {};
 const float trace=r[0][0]+r[1][1]+r[2][2];
 const float a=std::acos(std::clamp((trace-1.f)*.5f,-1.f,1.f));
 if(a>2.95f)return {};
 out={m,a};
 // Preserve the swing axis even on a large impulse. Never feed the position
 // error or solver scale into the display. Normal XML travel fits inside 0.35.
 if(a>.35f){
  float u[3]={r[2][1]-r[1][2],r[0][2]-r[2][0],r[1][0]-r[0][1]};
  float length=std::sqrt(u[0]*u[0]+u[1]*u[1]+u[2]*u[2]);
  if(length<.001f)return {};
  for(auto& e:u)e/=length;
  const float c=std::cos(.35f),s=std::sin(.35f);
  for(int i=0;i<3;++i)for(int j=0;j<3;++j)
   out.rotation.entry[i][j]=u[i]*u[j]*(1-c)+(i==j?c:((j==(i+1)%3)?-s:s)*u[3-i-j]);
 }
 return out;
}
// No references to scene objects survive a pass. Only the passive node in
// our equipment file receives a rotation. It is neither an FSMP body nor
// a parent of one, and its translation always stays at the physical hinge.
inline bool Name(std::string_view name,std::string_view exact){
 if(name==exact)return true;
 constexpr std::string_view prefix="hdtSSEPhysics_AutoRename_Armor_";
 if(!name.starts_with(prefix))return false;
 name.remove_prefix(prefix.size());
 if(name.size()!=9+exact.size()||name[8]!=' '||name.substr(9)!=exact)return false;
 for(auto c:name.substr(0,8))if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F')))return false;
 return true;
}
inline bool Update(RE::NiNode* grip,Clock::time_point now=Clock::now()){
 if(!grip)return false;
 RE::NiNode *base=nullptr,*solver=nullptr,*pivot=nullptr;
 for(const auto& child:grip->GetChildren()){
  auto* n=child?child->AsNode():nullptr;
  if(!n||n->parent!=grip)continue;
  const auto* label=n->name.c_str();
  if(!label)continue;
  if(Name(label,"DWL_Held_SMP_Anchor")){if(base)return false;base=n;}
  else if(Name(label,"DWL_Held_SMP_Swing")){if(solver)return false;solver=n;}
  else if(Name(label,"DWL_Held_DisplayPivot")){if(pivot)return false;pivot=n;}
 }
 if(!pivot||!base||!solver)return false;
 const auto sample=Read(base->world,solver->world);
 // Multiple animation passes may immediately follow the first one with a
 // reset rest pose. Retain only the rotation already on the same pivot.
 static thread_local Clock::time_point lastMotion{};
 if(sample.angle>.00035f){
  lastMotion=now;pivot->local.rotate=sample.rotation;
 }else if(now-lastMotion>std::chrono::milliseconds(48)){
  pivot->local.rotate=Rotation{};
 }
 return true;
}
}
