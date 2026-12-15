#pragma once
#include <RE/Skyrim.h>
#include <REL/Relocation.h>
#include <array>
#include <chrono>
#include <cmath>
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

// A visual-only, unskinned flame. No forms, magic effect, spawned item, DLL hooks
// or game saves. It is a separate scene object and cannot gate the point light.
class VisibleLanternFlame {
 using Clock=std::chrono::steady_clock;
 std::array<RE::NiPointer<RE::NiNode>,2> meshCache;
 RE::NiPointer<RE::NiNode> instance;
 RE::NiPointer<RE::NiNode> anchor;
 RE::NiPointer<RE::BSGeometry> baked;
 int variant{-1};
 Clock::time_point retry{};
 Clock::time_point started{};
 void RestoreBaked(){
  if(baked)baked->SetAppCulled(false);
  baked.reset();
 }
 public:
 void Clear(){
  RestoreBaked();
  if(instance){
   instance->SetAppCulled(true);
   if(instance->parent)instance->parent->DetachChild(instance.get());
  }
  instance.reset();anchor.reset();variant=-1;retry={};
 }
 bool Sync(RE::PlayerCharacter* actor,bool on,int position,int kind,RE::TESObjectARMO* armor){
  if(!on||!actor||kind<0||kind>1){Clear();return false;}
  auto* root=actor->Get3D(false);
  if(!root){Clear();return false;}
  auto mount=ResolveFlameMount(root,kind,position);
  auto* fallbackFlame=FindFlameVisual(root,kind);
  // The Biped slot is authoritative even when the armor mesh is not
  // traversable by name from the actor root in some skeleton replacers.
  if(armor){
   if(const auto& biped=actor->GetBiped(false);biped){
    for(const auto& part:biped->objects){
     if(part.item!=armor||!part.partClone)continue;
     if(auto* embedded=FindFlameVisual(part.partClone.get(),kind))fallbackFlame=embedded;
     if(const auto precise=FindFlameMount(part.partClone.get(),kind);precise.bone){
      const auto expected=mount.bone?mount.bone->world*mount.center:root->world.translate;
      if(PlausibleFlameMount(precise,expected))mount=precise;
     }
     break;
    }
   }
  }
  if(!mount.bone){Clear();return false;}
  const auto now=Clock::now();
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
   node->local.translate=mount.center;
   mount.bone->AttachChild(node,true);
   if(node->parent!=mount.bone)return false;
   instance.reset(node);anchor.reset(mount.bone);variant=kind;started=now;
  }

  const float seconds=std::chrono::duration<float>(now-started).count();
  const float sway=std::sin(seconds*17.f);
  // The core sits above the wick; only a small pulse and a slight lean.
  const float scale=1.f+.055f*sway+.025f*std::sin(seconds*28.f+.7f);
  instance->local.translate=mount.center;
  instance->local.translate.x+=.10f*std::sin(seconds*12.f);
  instance->local.scale=scale;
  instance->world=mount.bone->world*instance->local;
  RE::NiUpdateData params{};
  instance->Update(params);
  if(baked.get()!=fallbackFlame){
   RestoreBaked();
   baked.reset(fallbackFlame);
  }
  // Old baked flame is a fallback if live instantiation is unavailable.
  // Hide it only after the separate effect is actually attached.
  if(baked)baked->SetAppCulled(true);
  return true;
 }
};
}
