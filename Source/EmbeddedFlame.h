#pragma once
#include <RE/Skyrim.h>
#include <cmath>
#include <string_view>

namespace dwl {
inline constexpr auto ironFlameName="DWL_Iron_EmbeddedFlame057";
inline constexpr auto nordicFlameName="DWL_Nordic_EmbeddedFlame057";
inline constexpr auto ironParticles="DWL_Iron_DonorParticles057";
inline constexpr auto nordicParticles="DWL_Nordic_DonorParticles057";

inline int EmbeddedFlameKind(std::string_view n){
 if(n.find(ironFlameName)!=n.npos)return 0;
 if(n.find(nordicFlameName)!=n.npos)return 1;
 return -1;
}
inline int ParticleKind(std::string_view n){
 if(n.find(ironParticles)!=n.npos)return 0;
 if(n.find(nordicParticles)!=n.npos)return 1;
 return -1;
}
inline void SwitchControllers(RE::NiAVObject* object,bool start,float now,unsigned depth=0){
 if(!object||depth>24)return;
 unsigned count=0;
 for(auto* c=object->GetControllers();c&&count<32;c=c->GetNext(),++count){
  if(!c->flags.any(RE::NiTimeController::Flag::kManagerControlled)){
   if(start)c->Start(now);else c->Stop();
  }
 }
 if(auto* node=object->AsNode()){
  for(const auto& child:node->GetChildren())SwitchControllers(child.get(),start,now,depth+1);
 }
}
inline void HideDonor(RE::NiAVObject* object){
 if(object&&!object->GetAppCulled()){
  object->SetAppCulled(true);
  SwitchControllers(object,false,0.f);
 }
}
struct EmbeddedFlameResult {
 int selected{},revealed{},oldMeshes{},particles{};
 void Merge(const EmbeddedFlameResult& other){
  selected+=other.selected;revealed+=other.revealed;oldMeshes+=other.oldMeshes;particles+=other.particles;
 }
};
struct BakedDonor {
 RE::NiAVObject* atlas{};
 RE::NiNode* particleRoot{};
 int oldMeshes{};
};
inline void CollectDonor(RE::NiAVObject* object,int kind,BakedDonor& result,unsigned depth=0){
 if(!object||depth>48)return;
 const auto* label=object->name.c_str();
 const std::string_view name=label?label:"";
 if(const int particleKind=ParticleKind(name);particleKind>=0){
  if(particleKind==kind&&!result.particleRoot)result.particleRoot=object->AsNode();
  else if(object!=result.particleRoot)HideDonor(object);
  return;
 }
 if(const int appearance=EmbeddedFlameKind(name);appearance>=0){
  if(appearance==kind&&!result.atlas)result.atlas=object;
  else if(object!=result.atlas)object->SetAppCulled(true);
  return;
 }
 if(name.find("EmbeddedFlame056")!=name.npos||name.find("DWL_Test_DWL_FlameVisual")!=name.npos||
    name.find("DWL_Nordic_FlameVisual")!=name.npos){
  object->SetAppCulled(true);++result.oldMeshes;
  return;
 }
 if(auto* node=object->AsNode()){
  for(const auto& child:node->GetChildren())CollectDonor(child.get(),kind,result,depth+1);
 }
}

// Drive the emitter transform from the same drawn bone used by the skinned
// atlas witness. Move the existing NIF node, not a cloned/attached FX object.
inline bool UpdateDonorParticles(RE::NiNode* embedded,RE::NiAVObject* witness,float gameTime){
 if(!embedded||!embedded->parent||!witness||!std::isfinite(gameTime))return false;
 auto* shape=witness->AsGeometry();
 if(!shape)return false;
 auto* skin=shape->GetGeometryRuntimeData().skinInstance.get();
 if(!skin||!skin->skinData||skin->skinData->bones!=1||!skin->skinData->boneData||!skin->bones||!skin->bones[0])return false;
 const auto* draw=skin->boneWorldTransforms?skin->boneWorldTransforms[0]:nullptr;
 if(!draw)draw=&skin->bones[0]->world;
 const auto mark=shape->GetModelData().modelBound.center;
 RE::NiTransform fit{};
 fit.translate=skin->skinData->boneData[0].skinToBone*mark;
 // The named mount itself is unit scale. Its child retains the donor's
 // authored scale, so scaling it again would shrink the actual fire.
 const auto desired=*draw*fit;
 const auto parent=embedded->parent->world;
 if(!std::isfinite(parent.scale)||std::abs(parent.scale)<.0001f||
    !std::isfinite(desired.translate.x)||!std::isfinite(desired.translate.y)||!std::isfinite(desired.translate.z))return false;
 embedded->local=parent.Invert()*desired;
 embedded->world=desired;
 if(embedded->GetAppCulled()){
  embedded->SetAppCulled(false);
  SwitchControllers(embedded,true,gameTime);
 }
 RE::NiUpdateData params{};params.time=gameTime;embedded->Update(params);
 return !embedded->GetAppCulled();
}
inline EmbeddedFlameResult ApplyDonor(BakedDonor result,bool lit,float gameTime){
 EmbeddedFlameResult out;
 out.oldMeshes=result.oldMeshes;
 if(result.atlas){
  out.selected=1;
  // A soft frame from the very same donor atlas remains available if the
  // particle-controller graph cannot initialize; no substitute core texture.
  result.atlas->SetAppCulled(!lit);
  if(!result.atlas->GetAppCulled())out.revealed=1;
 }
 if(lit&&UpdateDonorParticles(result.particleRoot,result.atlas,gameTime))out.particles=1;
 else HideDonor(result.particleRoot);
 return out;
}
inline EmbeddedFlameResult SyncEmbeddedFlame(RE::PlayerCharacter* actor,int kind,bool lit,
                                             RE::TESObjectARMO* armor,RE::TESObjectARMA* addon){
 EmbeddedFlameResult result;
 if(!actor)return result;
 const float time=lit?RE::Main::QFrameAnimTime():0.f;
 auto scan=[&](bool first){
  BakedDonor view;
  bool hasActivePart=false;
  if(const auto& biped=actor->GetBiped(first);biped){
   for(const auto& part:biped->objects){
    if(!part.partClone||!((armor&&part.item==armor)||(addon&&part.addon==addon)))continue;
    hasActivePart=true;
    CollectDonor(part.partClone.get(),kind,view);
   }
  }
  // Avoid selecting an initially culled FSMP skeleton copy over the worn part.
  if(!hasActivePart)CollectDonor(actor->Get3D(first),kind,view);
  result.Merge(ApplyDonor(view,lit,time));
 };
 scan(false);
 if(auto* first=actor->Get3D(true);first&&first!=actor->Get3D(false))scan(true);
 return result;
}
}
