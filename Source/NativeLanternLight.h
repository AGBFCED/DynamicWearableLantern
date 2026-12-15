#pragma once

#include <RE/Skyrim.h>
#include <REL/Relocation.h>
#include "State.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace dwl {
struct LightOffset {float x,y,z;};
// Exported bind-pose flame centers in the three shipped ON models.
inline constexpr std::array<LightOffset,3> kModelFlame{{
 {16.164f,-9.882f,62.681f}, {14.884f,9.100f,62.681f}, {-14.884f,9.100f,62.681f}
}};
inline constexpr std::array<LightOffset,3> kSwingFlame{{
 {0.0f,0.0f,-12.635f},{0.0f,0.0f,-12.635f},{0.0f,0.0f,-12.635f}
}};
#include "NordicFlame.inc"

// This bridge is called only behind the exact Skyrim SE 1.5.97 loader gate.
// Engine signatures + Address Library IDs: maintained alandtse CommonLibSSE-NG,
// RE/N/NiPointLight.h, RE/B/BSShaderManager.h and RE/S/ShadowSceneNode.cpp.
// 3.5.3 has the point-light object layout but does not expose these functions.
namespace render {
struct CreateLightParams {
 bool dynamic{}, shadow{}, portalStrict{}, landscape{}, water{}, neverFades{};
 float fov{}, falloff{}, nearDistance{}, depthBias{};
 std::uint32_t graph{};
 RE::NiAVObject* restrictedNode{};
 void* lensFlareData{};
};
static_assert(sizeof(CreateLightParams)==0x30 && offsetof(CreateLightParams,fov)==0x08 &&
              offsetof(CreateLightParams,graph)==0x18 && offsetof(CreateLightParams,restrictedNode)==0x20);

inline RE::ShadowSceneNode* MainShadowScene(){
 // shadowSceneNode[0] is the first member of BSShaderManager::State.
 static REL::Relocation<RE::ShadowSceneNode**> shaderState{REL::ID(513211)};
 return *shaderState.get();
}
inline RE::NiPointLight* NewPoint(){
 auto* storage=RE::malloc<RE::NiPointLight>(0x150);
 if(!storage)return nullptr;
 using Construct=RE::NiPointLight*(*)(RE::NiPointLight*);
 static REL::Relocation<Construct> construct{REL::ID(69583)};
 return construct(storage);
}
inline void SetAttenuation(RE::NiPointLight* light,float radius){
 using Attenuate=void(*)(RE::NiPointLight*,float);
 static REL::Relocation<Attenuate> attenuate{REL::ID(17224)};
 attenuate(light,radius);
}
inline RE::BSLight* Register(RE::ShadowSceneNode* scene,RE::NiLight* point){
 using Add=RE::BSLight*(*)(RE::ShadowSceneNode*,RE::NiLight*,const CreateLightParams&);
 static REL::Relocation<Add> add{REL::ID(99692)};
 CreateLightParams args{};
 args.dynamic=true; args.landscape=true; args.water=true; args.neverFades=true;
 args.falloff=1.0f;
 return add(scene,point,args);
}
inline void Remove(RE::ShadowSceneNode* scene,const RE::NiPointer<RE::BSLight>& handle){
 using Drop=void(*)(RE::ShadowSceneNode*,const RE::NiPointer<RE::BSLight>&);
 static REL::Relocation<Drop> drop{REL::ID(99698)};
 drop(scene,handle);
}
}

// One transient render light, not a Form or a saved/spawned object.
// Accessed only on the main game queue (and SKSE game-session callbacks).
class NativeLanternLight {
 RE::NiPointer<RE::NiPointLight> point;
 RE::NiPointer<RE::BSLight> handle;
 RE::NiPointer<RE::NiNode> anchor;
 RE::ShadowSceneNode* scene{};
 int preset{-1},lanternKind{-1};
 RE::FormID cell{};
public:
 bool IsRegistered() const {return handle.get()!=nullptr;}
 void Clear(){
  if(point) {
   point->GetLightRuntimeData().fade=0.0f;
   point->SetAppCulled(true);
  }
  if(handle&&scene&&scene==render::MainShadowScene())render::Remove(scene,handle);
  if(point&&point->parent)point->parent->DetachChild(point.get());
  handle.reset();point.reset();anchor.reset();
  scene=nullptr;preset=-1;lanternKind=-1;cell=0;
 }
 void UpdateTuning(LightTuning tuning){
  if(!point)return;
  auto& d=point->GetLightRuntimeData();
  if(d.radius.x!=tuning.radius){
   d.radius.x=tuning.radius;d.radius.y=tuning.radius;
   render::SetAttenuation(point.get(),tuning.radius);
  }
  if(d.fade!=tuning.brightness)d.fade=tuning.brightness;
 }
 bool Sync(RE::PlayerCharacter* actor,bool on,int pos,int kind=0,LightTuning tuning={}){
  if(!on||!actor||pos<0||pos>=3){Clear();return false;}
  auto* root=actor->Get3D(false);
  auto* parentCell=actor->GetParentCell();
  if(!root||!parentCell){Clear();return false;}
  auto* world=render::MainShadowScene();
  if(!world){Clear();return false;}

  auto* socket=root->AsNode();
  auto offset=kModelFlame[pos];
  static const RE::BSFixedString swingName("DWL_SMP_Swing");
  static const RE::BSFixedString nordicSwingName("DWL_Nordic_SMP_Swing");
  if(auto* object=root->GetObjectByName(kind==1?nordicSwingName:swingName)){
   if(auto* swing=object->AsNode()){
    socket=swing;
    offset=(kind==1?kNordicSwingFlame:kSwingFlame)[pos];
   }
  }
  if(!socket){Clear();return false;}
  const auto cellID=parentCell->GetFormID();
  if(handle&&point&&point->parent==socket&&anchor.get()==socket&&scene==world&&preset==pos&&lanternKind==kind&&cell==cellID){UpdateTuning(tuning);return true;}

  Clear();
  RE::NiPointer<RE::NiPointLight> next(render::NewPoint());
  if(!next)return false;
  next->name="DWL_NativeLanternPoint";
  auto& data=next->GetLightRuntimeData();
  data.ambient=RE::NiColor{0.0f,0.0f,0.0f};
  data.diffuse=RE::NiColor{1.0f,0.72f,0.39f};
  constexpr float radius=380.0f;
  data.radius=RE::NiPoint3{radius,radius,0.0f};
  data.fade=1.35f;
  render::SetAttenuation(next.get(),radius);
  next->local.translate=RE::NiPoint3{offset.x,offset.y,offset.z};
  socket->AttachChild(next.get(),true);
  next->world=socket->world*next->local;
  RE::NiPointer<RE::BSLight> registration(render::Register(world,next.get()));
  if(!registration) {
   if(next->parent)next->parent->DetachChild(next.get());
   return false;
  }

  point=std::move(next);handle=std::move(registration);
  anchor.reset(socket);scene=world;preset=pos;lanternKind=kind;cell=cellID;
  return true;
 }
};
}
