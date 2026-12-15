#pragma once
#include <RE/Skyrim.h>
#include <REL/Relocation.h>
#include <array>
#include <chrono>
#include <cmath>
#include <string_view>
#include <cstdint>
#include "NativeLanternLight.h"

namespace dwl {
namespace flame_model {
// CommonLibSSE-NG BSModelDB::Demand, SE Address Library 74040.
// Thin backport for the pinned 3.5.3 headers, gated by Skyrim SE 1.5.97.
struct LoadArgs {
 std::uint32_t lodMultiplier{0},textureLoadLevel{3};
 bool primary{true},secondary{false},useCache{true},postProcess{true};
};
static_assert(sizeof(LoadArgs)==12);
inline bool Load(const char* path,RE::NiPointer<RE::NiNode>& out){
 using Demand=std::uint32_t(*)(const char*,RE::NiPointer<RE::NiNode>&,const LoadArgs&);
 static REL::Relocation<Demand> fn{REL::ID(74040)};
 return fn(path,out,LoadArgs{})==0&&out.get();
}
}

// Fit the effect to the mesh that is actually rendered as the lantern. These
// centers are derived from the furnished wick/window and cage's bind bounds
// for all six wear NIFs. They are not actor/world placement offsets.
struct BodyFlameMount {
 RE::NiNode* bone{};
 const RE::NiTransform* drawPose{};
 RE::NiPoint3 center{};
 RE::BSGeometry* body{};
};
inline RE::BSGeometry* FindWornGeometry(RE::NiAVObject* object,std::string_view named,unsigned depth=0){
 if(!object||depth>32)return nullptr;
 if(auto* shape=object->AsGeometry()){
  const auto* label=shape->name.c_str();
  if(label){
   const std::string_view n(label);
   if(n==named||n.ends_with(named)||n.starts_with(named))return shape;
  }
  return nullptr;
 }
 if(auto* node=object->AsNode()){
  for(const auto& child:node->GetChildren())
   if(auto* shape=FindWornGeometry(child.get(),named,depth+1))return shape;
 }
 return nullptr;
}
inline BodyFlameMount MountFromBody(RE::BSGeometry* shape,float zFromBody){
 if(!shape)return {};
 auto* skin=shape->GetGeometryRuntimeData().skinInstance.get();
 if(!skin||!skin->bones||!skin->bones[0]||!skin->skinData||skin->skinData->bones!=1||!skin->skinData->boneData)return {};
 auto* bone=skin->bones[0]->AsNode();
 if(!bone)return {};
 auto mark=shape->GetModelData().modelBound.center;
 mark.z+=zFromBody;
 const auto local=skin->skinData->boneData[0].skinToBone*mark;
 if(!std::isfinite(local.x)||!std::isfinite(local.y)||!std::isfinite(local.z))return {};
 const auto* draw=skin->boneWorldTransforms?skin->boneWorldTransforms[0]:nullptr;
 return {bone,draw?draw:&bone->world,local,shape};
}
inline BodyFlameMount FindLanternBodyMount(RE::NiAVObject* scope,int kind){
 if(kind==1)return MountFromBody(FindWornGeometry(scope,"DWL_Nordic_Body"),-1.5838f);
 if(kind!=0)return {};
 if(auto m=MountFromBody(FindWornGeometry(scope,"DWL_Test_Wick"),1.8200f);m.bone)return m;
 return MountFromBody(FindWornGeometry(scope,"DWL_Test_GlassShell"),-1.4350f);
}
inline BodyFlameMount ResolveWornFlameMount(RE::PlayerCharacter* actor,int kind,RE::TESObjectARMO* armor,RE::TESObjectARMA* addon){
 if(!actor)return {};
 if(const auto& biped=actor->GetBiped(false);biped){
  for(const auto& part:biped->objects){
   if(!part.partClone||!((armor&&part.item==armor)||(addon&&part.addon==addon)))continue;
   if(auto m=FindLanternBodyMount(part.partClone.get(),kind);m.bone)return m;
  }
 }
 // Some skeleton replacers nest the equipment below the root but don't populate
 // partClone. This still requires the exact skinned body; never use root offsets
 // or an independently named bone to place the visible flame.
 return FindLanternBodyMount(actor->Get3D(false),kind);
}

// The supplied particle group is independent of the donor's spell graph.
inline void StartSuppliedFlameControllers(RE::NiAVObject* object,float now,unsigned depth=0){
 if(!object||depth>32)return;
 unsigned count=0;
 for(auto* ctl=object->GetControllers();ctl&&count<32;ctl=ctl->GetNext(),++count){
  if(!ctl->flags.any(RE::NiTimeController::Flag::kManagerControlled))ctl->Start(now);
 }
 if(auto* node=object->AsNode())
  for(const auto& child:node->GetChildren())StartSuppliedFlameControllers(child.get(),now,depth+1);
}

// A visual-only, unskinned flame. No forms, magic effect, spawned item, DLL hooks
// or game saves. It is a separate scene object and cannot gate the point light.
class VisibleLanternFlame {
 using Clock=std::chrono::steady_clock;
 std::array<RE::NiPointer<RE::NiNode>,2> meshCache;
 RE::NiPointer<RE::NiNode> instance;
 RE::NiPointer<RE::NiNode> anchor;
 RE::NiTransform authored{};
 int variant{-1};
 Clock::time_point retry{};
 float lastAnimTime{};

 public:
 void Clear(){
  if(instance){
   instance->SetAppCulled(true);
   if(instance->parent)instance->parent->DetachChild(instance.get());
  }
  instance.reset();anchor.reset();variant=-1;retry={};lastAnimTime=0.f;
 }
 bool Sync(RE::PlayerCharacter* actor,bool on,int kind,RE::TESObjectARMO* armor,RE::TESObjectARMA* addon){
  if(!on||!actor||kind<0||kind>1){Clear();return false;}
  const auto mount=ResolveWornFlameMount(actor,kind,armor,addon);
  if(!mount.bone){Clear();return false;}
  const auto now=Clock::now();
  const auto frameTime=RE::Main::QFrameAnimTime();
  if(instance&&(variant!=kind||instance->parent!=mount.bone||anchor.get()!=mount.bone))Clear();
  if(!instance){
   if(now<retry)return false;
   retry=now+std::chrono::seconds(2);
   const char* file=kind==1?"DWL\\Ignition\\InnerFlameNordic.nif":"DWL\\Ignition\\InnerFlameIron.nif";
   auto& src=meshCache[kind];
   if(!src&&!flame_model::Load(file,src)){src.reset();return false;}
   RE::NiPointer<RE::NiObject> copy;
   src->CreateDeepCopy(copy);
   auto* node=copy?copy->AsNode():nullptr;
   if(!node||node==src.get())return false;
   node->SetAppCulled(false);
   authored=node->local;
   mount.bone->AttachChild(node,true);
   if(node->parent!=mount.bone)return false;
   instance.reset(node);anchor.reset(mount.bone);variant=kind;
   StartSuppliedFlameControllers(instance.get(),frameTime);
   lastAnimTime=frameTime;
  }
  // Align with the exact pose the rendered cage uses, including the live
  // FSMP matrix (which may be different from the animation node's transform).
  RE::NiTransform fitted{};
  fitted.translate=mount.center;
  const auto desired=*mount.drawPose*fitted*authored;
  instance->local=mount.bone->world.Invert()*desired;
  instance->world=desired;
  if(frameTime<lastAnimTime)StartSuppliedFlameControllers(instance.get(),frameTime);
  lastAnimTime=frameTime;
  RE::NiUpdateData params{};params.time=frameTime;
  instance->Update(params);
  return true;
 }
};
}
