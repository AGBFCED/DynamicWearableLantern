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
inline bool SameMountPose(const RE::NiTransform& a,const RE::NiTransform& b){
 if(!ClosePoint(a.translate,b.translate,.10f)||!(std::abs(a.scale-b.scale)<.01f))return false;
 for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)
  if(!(std::abs(a.rotate.entry[i][j]-b.rotate.entry[i][j])<.01f))return false;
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
  if(!SameMountPose(old,MountPose(0))&&!SameMountPose(old,MountPose(1))&&!SameMountPose(old,MountPose(2)))continue;
  if(move&&!SameMountPose(old,target)){
   const auto newSwing=(target*old.Invert())*swing->local;
   if(!ClosePoint(newSwing.translate,target.translate,5.f)||!(std::abs(newSwing.scale-1.f)<.05f))continue;
   anchor->local=target;swing->local=newSwing;
   RE::NiUpdateData update{};
   anchor->UpdateWorldData(&update);swing->UpdateWorldData(&update);
  }
  const auto worldAnchor=parent->world*target.translate;
  if(SameMountPose(anchor->local,target)&&ClosePoint(anchor->world.translate,worldAnchor,.35f)&&ClosePoint(swing->world.translate,worldAnchor,5.f))return true;
 }
 return false;
}
}
