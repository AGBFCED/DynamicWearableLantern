#pragma once
#include <RE/Skyrim.h>
#include <cstdint>
#include <string_view>
#include "State.h"
#include "HeldLantern.h"

namespace dwl {
inline constexpr auto ironFlameName = "DWL_Iron_EmbeddedFlame056";
inline constexpr auto nordicFlameName = "DWL_Nordic_EmbeddedFlame056";
inline constexpr auto heldFlameName = "DWL_Held_EmbeddedFlame";

inline int EmbeddedFlameKind(std::string_view n){
 if(n.find(ironFlameName)!=n.npos)return 0;
 if(n.find(nordicFlameName)!=n.npos)return 1;
 if(n.find(heldFlameName)!=n.npos)return 2;
 return -1;
}
struct EmbeddedFlameResult {
 int selected{},revealed{},oldMeshes{};
 void Merge(const EmbeddedFlameResult& other){
  selected+=other.selected;revealed+=other.revealed;oldMeshes+=other.oldMeshes;
 }
};
inline void ScanEmbedded(RE::NiAVObject* object,int kind,bool lit,EmbeddedFlameResult& result,unsigned depth=0){
 if(!object||depth>48)return;
 if(auto* node=object->AsNode()){
  for(const auto& child:node->GetChildren())ScanEmbedded(child.get(),kind,lit,result,depth+1);
  return;
 }
 const auto* label=object->name.c_str();
 if(!label)return;
 std::string_view name(label);
 const int flavor=EmbeddedFlameKind(name);
 if(flavor>=0){
  const int rig=PresentationRig(kind);
  const bool show=lit&&rig==flavor;
  object->SetAppCulled(!show);
  if(rig==flavor){++result.selected;if(!object->GetAppCulled())++result.revealed;}
 }else if(name.find("DWL_Test_DWL_FlameVisual")!=name.npos||name.find("DWL_Nordic_FlameVisual")!=name.npos){
  object->SetAppCulled(true);
  ++result.oldMeshes;
 }
}
// Prefer the installed slot's actual clone. Some equipment trees are mounted
// below the actor, but others aren't reached by the usual name search.
inline RE::NiAVObject* FindHeldClone(RE::PlayerCharacter* actor,RE::TESObjectARMO* armor,RE::TESObjectARMA* addon){
 if(!actor||!armor||!addon)return nullptr;
 const auto& biped=actor->GetBiped(false);
 if(!biped)return nullptr;
 for(const auto& part:biped->objects){
  if(part.partClone&&part.item==armor&&part.addon==addon)return part.partClone.get();
 }
 return nullptr;
}
inline EmbeddedFlameResult SyncEmbeddedFlame(RE::PlayerCharacter* actor,int kind,bool lit,
                                             RE::TESObjectARMO* armor,RE::TESObjectARMA* addon){
 EmbeddedFlameResult result;
 if(!actor)return result;
 auto scan=[&](bool first){
  EmbeddedFlameResult pass;
  if(const auto& biped=actor->GetBiped(first);biped){
   for(const auto& part:biped->objects){
    if(!part.partClone||!((armor&&part.item==armor)||(addon&&part.addon==addon)))continue;
    ScanEmbedded(part.partClone.get(),kind,lit,pass);
   }
  }
  if(!pass.selected&&!IsHeldKind(kind))ScanEmbedded(actor->Get3D(first),kind,lit,pass);
  result.Merge(pass);
 };
 scan(false);
 if(auto* first=actor->Get3D(true);first&&first!=actor->Get3D(false))scan(true);
 return result;
}
}
