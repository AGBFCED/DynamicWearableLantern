#pragma once
#include "NativeLanternLight.h"
#include <cmath>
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
inline RE::NiNode* MountSkinBone(RE::NiAVObject* root,const RE::BSFixedString& name){
 auto* object=root?root->GetObjectByName(name):nullptr;
 auto* geom=object?object->AsGeometry():nullptr;
 if(!geom)return nullptr;
 const auto* skin=geom->GetGeometryRuntimeData().skinInstance.get();
 return skin&&skin->bones&&skin->skinData&&skin->skinData->bones==1&&skin->bones[0]?skin->bones[0]->AsNode():nullptr;
}
inline bool ApplyLiveMount(RE::PlayerCharacter* actor,RE::TESObjectARMO* armor,RE::TESObjectARMA* addon,int kind,int pos,bool move){
 const int rig=LanternRig(kind);
 if(!actor||!armor||!addon||rig<0||pos<0||pos>2)return false;
 const auto& biped=actor->GetBiped(false);
 if(!biped)return false;
 static const RE::BSFixedString clips[]={RE::BSFixedString("DWL_Test_BeltClip"),RE::BSFixedString("DWL_Nordic_BeltClip")};
 static const RE::BSFixedString flames[]={RE::BSFixedString(ironFlameName),RE::BSFixedString(nordicFlameName)};
 static const RE::BSFixedString pelvis("NPC Pelvis [Pelv]");
 const auto target=MountPose(pos);
 for(const auto& part:biped->objects){
  if(!part.partClone||part.item!=armor||(part.addon&&part.addon!=addon))continue;
  auto* anchor=MountSkinBone(part.partClone.get(),clips[rig]);
  auto* swing=MountSkinBone(part.partClone.get(),flames[rig]);
  if(!anchor||!swing||anchor==swing||!anchor->parent||anchor->parent!=swing->parent||anchor->parent->name!=pelvis)continue;
  auto* parent=anchor->parent;
  const auto old=anchor->local;
  int from=-1;
  float yaw=0;
  for(int i=0;i<3;++i)if(ReadHeading(old,MountPose(i),yaw)){from=i;break;}
  if(from<0)continue;
  if(move&&from!=pos){
   const auto targetOriented=WithHeading(target,MoveHeading(kind,from,pos,yaw));
   const auto newSwing=(targetOriented*old.Invert())*swing->local;
   if(!ClosePoint(newSwing.translate,target.translate,5.f)||!(std::abs(newSwing.scale-1.f)<.05f))continue;
   anchor->local=targetOriented;swing->local=newSwing;
   RE::NiUpdateData update{};
   anchor->UpdateWorldData(&update);swing->UpdateWorldData(&update);
  }
  const auto worldAnchor=parent->world*target.translate;
  float verifiedYaw=0;
  if(ReadHeading(anchor->local,target,verifiedYaw)&&ClosePoint(anchor->world.translate,worldAnchor,.35f)&&ClosePoint(swing->world.translate,worldAnchor,5.f))return true;
 }
 return false;
}
}
