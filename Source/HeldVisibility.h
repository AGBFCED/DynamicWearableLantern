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
inline constexpr bool CanRestore(bool drawn,bool third,bool twoHanded,float actorAlpha,float invisibility){
 return drawn&&third&&!twoHanded&&actorAlpha>=.999f&&actorAlpha<=1.001f&&invisibility<=0.f;
}
inline constexpr bool Faded(float value){return value>=0.f&&value<.999f;}
#ifndef DWL_HOST_TEST
// Only touch solid skinned shapes belonging to this equipped ARMO/ARMA pair.
// A shield swap can leave a hidden clone or faded material after drawing.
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
 if(geo->GetAppCulled())geo->SetAppCulled(false);
 // Avoid altering shared materials on other gear.
 if(lighting->GetRefCount()==1){
  if(Faded(lighting->alpha))lighting->alpha=1.f;
  if(Faded(lighting->QMaterialAlpha()))lighting->SetMaterialAlpha(1.f);
 }
 return 1;
}
inline void Restore(RE::PlayerCharacter* p,RE::NiAVObject* clone,RE::NiNode* grip){
 if(!clone||!grip||!p||!grip->parent||!grip->parent->name.c_str()||
    std::string_view(grip->parent->name.c_str())!=hand)return;
 if(!CanRestore(p->IsWeaponDrawn(),true,false,p->GetAlpha(),
                p->GetActorValue(RE::ActorValue::kInvisibility)))return;
 if(RestoreParts(clone,grip)>0&&clone->AsNode()&&clone->GetAppCulled()&&
    clone!=p->Get3D(false)&&clone!=grip->parent&&clone!=grip)clone->SetAppCulled(false);
}
#endif
}
