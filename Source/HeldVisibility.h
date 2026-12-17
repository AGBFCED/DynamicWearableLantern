#pragma once
#include <cmath>
#include <string_view>
#include "HeldLantern.h"
namespace dwl::carry {
inline constexpr std::string_view hand="NPC L Hand [LHnd]";
inline constexpr bool IsOpaquePart(std::string_view name){
 return name.starts_with("DWL_") && name.find("EmbeddedFlame")==name.npos &&
        name.find("FlameVisual")==name.npos && name.find("Flamewarmcore")==name.npos;
}
// The arm animation can end before the equipment fade or shield swap does.
// Re-evaluate the current model on each game task, including after sheathing.
struct HeldView {
 bool third{},drawn{},twoHanded{};
 constexpr bool Allowed()const{return third&&(!drawn||!twoHanded);}
 constexpr bool WristOnly()const{return drawn&&Allowed();}
 constexpr bool CanRestore(float actorAlpha,float invisibility)const{
  return Allowed()&&actorAlpha>=.999f&&actorAlpha<=1.001f&&invisibility<=0.f;
 }
};
inline constexpr bool Faded(float value){return value>=0.f&&value<.999f;}
#ifndef DWL_HOST_TEST
// Only touch solid skinned shapes belonging to this equipped ARMO/ARMA pair.
inline void RevealObject(RE::NiAVObject* object){
 if(object->GetAppCulled())object->SetAppCulled(false);
 if(Faded(object->fadeAmount))object->fadeAmount=1.f;
}
inline unsigned RestoreParts(RE::NiAVObject* item,RE::NiNode* grip,unsigned depth=0){
 if(!item||!grip||depth>12)return 0;
 if(auto* node=item->AsNode()){
  unsigned count=0;
  for(const auto& part:node->GetChildren())count+=RestoreParts(part.get(),grip,depth+1);
  return count;
 }
 auto* geo=item->AsGeometry();
 auto* name=item->name.c_str();
 if(!geo||!name||!IsOpaquePart(name))return 0;
 auto& data=geo->GetGeometryRuntimeData();
 auto* skin=data.skinInstance.get();
 if(!skin||!skin->skinData||skin->skinData->bones!=1||!skin->bones||
    !skin->bones[0]||skin->bones[0]->parent!=grip||data.properties[RE::BSGeometry::States::kProperty])return 0;
 auto* effect=data.properties[RE::BSGeometry::States::kEffect].get();
 auto* lighting=effect?netimmerse_cast<RE::BSLightingShaderProperty*>(effect):nullptr;
 if(!lighting||!lighting->material)return 0;
 RevealObject(geo);
 // Avoid altering shared materials on other gear.
 if(lighting->GetRefCount()==1){
  if(Faded(lighting->alpha))lighting->alpha=1.f;
  if(Faded(lighting->QMaterialAlpha()))lighting->SetMaterialAlpha(1.f);
 }
 return 1;
}
inline void Restore(RE::PlayerCharacter* p,RE::NiAVObject* clone,RE::NiNode* grip,HeldView view){
 if(!view.Allowed()||!clone||!grip||!p||!grip->parent||!grip->parent->name.c_str()||
    std::string_view(grip->parent->name.c_str())!=hand||
    !grip->name.c_str()||!IsHeldGripName(grip->name.c_str()))return;
 if(clone==p->Get3D(false)||clone==grip->parent||clone==grip)return;
 if(!view.CanRestore(p->GetAlpha(),p->GetActorValue(RE::ActorValue::kInvisibility)))return;
 if(RestoreParts(clone,grip)>0&&clone->AsNode())RevealObject(clone);
}
#endif
}
