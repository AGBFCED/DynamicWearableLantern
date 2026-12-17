#pragma once
#include "Flicker.h"
#include <chrono>

#include <RE/Skyrim.h>
#include <REL/Relocation.h>
#include "State.h"
#include "EmbeddedFlame.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cmath>

namespace dwl {
// The flame is skinned only to the lantern's swing bone. Use the mesh's
// skin instance rather than a global bone name: SMP may replace/rename it.
inline RE::BSGeometry* FindFlameVisual(RE::NiAVObject* root,int kind){
 const int rig=PresentationRig(kind);
 if(!root||rig<0)return nullptr;
 if(rig==2){
  static const RE::BSFixedString held(heldFlameName);
  if(auto* object=root->GetObjectByName(held))return object->AsGeometry();
  return nullptr;
 }
 static const RE::BSFixedString ironNew(ironFlameName),nordicNew(nordicFlameName);
 if(auto* object=root->GetObjectByName(rig==1?nordicNew:ironNew))
  if(auto* geometry=object->AsGeometry())return geometry;
 static const RE::BSFixedString iron("DWL_Test_DWL_FlameVisual");
 static const RE::BSFixedString nordic("DWL_Nordic_FlameVisual");
 if(auto* object=root->GetObjectByName(rig==1?nordic:iron))return object->AsGeometry();
 return nullptr;
}

struct FlameMount {RE::NiNode* bone{};RE::NiPoint3 center{};};
inline FlameMount FindFlameMount(RE::NiAVObject* root,int kind){
 auto* flame=FindFlameVisual(root,kind);
 if(!flame)return {};
 auto* skin=flame->GetGeometryRuntimeData().skinInstance.get();
 if(!skin||!skin->bones||!skin->skinData||skin->skinData->bones!=1||!skin->skinData->boneData)return {};
 auto* bone=skin->bones[0]?skin->bones[0]->AsNode():nullptr;
 if(!bone)return {};
 // Convert the fitted flame center from mesh space to the same bone-local
 // coordinates used by the renderer. No actor-origin or fixed XY fallback.
 const auto center=skin->skinData->boneData[0].skinToBone*flame->GetModelData().modelBound.center;
 return {bone,center};
}

// Keep the renderer serviceable during actor/armor 3D rebuilds and with
// custom meshes whose skin shape cannot be resolved. These are the tested
// placement offsets used in the 0.4.9 renderer, not a light on the player origin.
inline bool IsVerifiedLeftMount(RE::NiNode* bone){
 if(!bone||!bone->parent||!bone->parent->parent)return false;
 const auto* gripName=bone->parent->name.c_str();
 const auto* parentName=bone->parent->parent->name.c_str();
 if(gripName&&parentName&&IsHeldGripName(gripName)&&std::string_view(parentName)=="NPC L Hand [LHnd]")return true;
 bool shield=false,left=false;
 for(unsigned depth=0;bone&&depth<24;++depth){
  const char* label=bone->name.c_str();
  const std::string_view name=label?label:"";
  if(name=="NPC R Hand [RHnd]"||name=="NPC R Forearm [RLar]"||name=="NPC R UpperArm [RUar]")return false;
  shield|=name=="SHIELD";
  left|=name=="NPC L Hand [LHnd]"||name=="NPC L Forearm [LLar]"||name=="NPC L UpperArm [LUar]";
  bone=bone->parent;
 }
 return shield&&left;
}
struct LightOffset {float x,y,z;};
inline constexpr std::array<LightOffset,3> kModelFlame{{
 {16.164f,-9.882f,62.681f},{12.5981f,7.7024f,62.7505f},{-12.5981f,7.7024f,62.7505f}
}};
inline constexpr std::array<LightOffset,3> kSwingFlame{{
 {0.0f,0.0f,-12.635f},{0.0f,0.0f,-12.635f},{0.0f,0.0f,-12.635f}
}};
#include "NordicFlame.inc"
inline bool PlausibleFlameMount(const FlameMount& m,const RE::NiPoint3& expected){
 if(!m.bone)return false;
 const auto world=m.bone->world*m.center;
 const float x=world.x-expected.x,y=world.y-expected.y,z=world.z-expected.z;
 const float distance2=x*x+y*y+z*z;
 // A stale skeleton/skin can return a valid object at world origin or far
 // away during loads. Prefer the working worn offset until it settles.
 return std::isfinite(distance2)&&distance2<=50.f*50.f;
}
inline FlameMount ResolveFlameMount(RE::NiAVObject* root,int kind,int pos){
 const int rig=LanternRig(kind);
 if(!root||rig<0||pos<0||pos>=3)return {};
 const auto o=(rig==1?kNordicModelFlame:kModelFlame)[pos];
 const RE::NiPoint3 equippingOffset{o.x,o.y,o.z};
 const auto expected=root->world*equippingOffset;
 if(const auto nearest=FindFlameMount(root,kind);PlausibleFlameMount(nearest,expected))return nearest;
 static const RE::BSFixedString iron("DWL_SMP_Swing");
 static const RE::BSFixedString nordic("DWL_Nordic_SMP_Swing");
 if(auto* object=root->GetObjectByName(rig==1?nordic:iron)){
  if(auto* swing=object->AsNode()){
   const auto swingOffset=(rig==1?kNordicSwingFlame:kSwingFlame)[pos];
   const FlameMount candidate{swing,{swingOffset.x,swingOffset.y,swingOffset.z}};
   if(PlausibleFlameMount(candidate,expected))return candidate;
  }
 }
 return {root->AsNode(),equippingOffset};
}
// This bridge is called only behind the exact SE 1.5.97 / AE 1.6.1170 loader gate.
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
 static REL::Relocation<RE::ShadowSceneNode**> shaderState{REL::RelocationID(513211,390951)};
 return *shaderState.get();
}
inline RE::NiPointLight* NewPoint(){
 auto* storage=RE::malloc<RE::NiPointLight>(0x150);
 if(!storage)return nullptr;
 using Construct=RE::NiPointLight*(*)(RE::NiPointLight*);
 static REL::Relocation<Construct> construct{REL::RelocationID(69583,70967)};
 return construct(storage);
}
inline void SetAttenuation(RE::NiPointLight* light,float radius){
 using Attenuate=void(*)(RE::NiPointLight*,float);
 static REL::Relocation<Attenuate> attenuate{REL::RelocationID(17224,17626)};
 attenuate(light,radius);
}
inline RE::BSLight* Register(RE::ShadowSceneNode* scene,RE::NiLight* point){
 using Add=RE::BSLight*(*)(RE::ShadowSceneNode*,RE::NiLight*,const CreateLightParams&);
 static REL::Relocation<Add> add{REL::RelocationID(99692,106326)};
 CreateLightParams args{};
 args.dynamic=true; args.landscape=true; args.water=true; args.neverFades=true;
 args.falloff=1.0f;
 return add(scene,point,args);
}
inline void Remove(RE::ShadowSceneNode* scene,const RE::NiPointer<RE::BSLight>& handle){
 using Drop=void(*)(RE::ShadowSceneNode*,const RE::NiPointer<RE::BSLight>&);
 static REL::Relocation<Drop> drop{REL::RelocationID(99698,106332)};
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
 static float FlickeredBrightness(float base) noexcept {
  using FlameClock=std::chrono::steady_clock;
  static const auto epoch=FlameClock::now();
  const double elapsed=std::chrono::duration<double>(FlameClock::now()-epoch).count();
  return base*FlameFlickerFactor(elapsed);
 }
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
  const float brightness=FlickeredBrightness(tuning.brightness);
  if(d.fade!=brightness)d.fade=brightness;
 }
 bool Sync(RE::PlayerCharacter* actor,bool on,int pos,int kind=0,LightTuning tuning={},RE::NiAVObject* heldClone=nullptr){
  if(!on||!actor||pos<0||pos>=3){Clear();return false;}
  auto* root=actor->Get3D(false);
  auto* parentCell=actor->GetParentCell();
  if(!root||!parentCell){Clear();return false;}
  auto* world=render::MainShadowScene();
  if(!world){Clear();return false;}

  FlameMount mount{};
  if(IsHeldKind(kind)){
   // No waist or actor-origin fallback for a held item: fail dark until the
   // exact held clone and its actual skinned flame have loaded.
   static const RE::BSFixedString hand("NPC L Hand [LHnd]");
   auto* location=root->GetObjectByName(hand);
   if(location&&heldClone){
    const auto candidate=FindFlameMount(heldClone,kind);
    if(IsVerifiedLeftMount(candidate.bone)){
     if(PlausibleFlameMount(candidate,location->world.translate))mount=candidate;
    }
   }
  }else mount=ResolveFlameMount(root,kind,pos);
  auto* socket=mount.bone;
  if(!socket){Clear();return false;}
  const auto cellID=parentCell->GetFormID();
  if(handle&&point&&point->parent==socket&&anchor.get()==socket&&scene==world&&preset==pos&&lanternKind==kind&&cell==cellID){
   // Refresh from the equipment's actual world transform as well as inheriting
   // parent updates, including when SMP moves the wearing model.
   point->local.translate=mount.center;
   point->world=socket->world*point->local;
   UpdateTuning(tuning);return true;
  }

  Clear();
  RE::NiPointer<RE::NiPointLight> next(render::NewPoint());
  if(!next)return false;
  next->name="DWL_NativeLanternPoint";
  auto& data=next->GetLightRuntimeData();
  data.ambient=RE::NiColor{0.0f,0.0f,0.0f};
  const auto tint=LanternTint(HeldFamily(kind));
  data.diffuse=RE::NiColor{tint.r,tint.g,tint.b};
  data.radius=RE::NiPoint3{tuning.radius,tuning.radius,0.0f};
  data.fade=FlickeredBrightness(tuning.brightness);
  render::SetAttenuation(next.get(),tuning.radius);
  next->local.translate=mount.center;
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
