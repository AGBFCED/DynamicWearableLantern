#pragma once
#include <RE/Skyrim.h>
#include "Transfer.h"
namespace dwl {
// Touch only the worn DWL clone. Both branches stay skinned and simulated.
inline bool DualRig(RE::NiAVObject* clone){
 if(!clone)return false;
 static const RE::BSFixedString hand("DWL_Held_EmbeddedFlame"),iron("DWL_Iron_EmbeddedFlame056"),nord("DWL_Nordic_EmbeddedFlame056");
 return clone->GetObjectByName(hand)&&(clone->GetObjectByName(iron)||clone->GetObjectByName(nord));
}
inline void ShowRig(RE::NiAVObject* object,bool hand,bool lit,unsigned depth=0){
 if(!object||depth>20)return;
 if(auto* n=object->AsNode()){
  for(auto& c:n->GetChildren())ShowRig(c.get(),hand,lit,depth+1);
  return;
 }
 auto* name=object->name.c_str();
 if(!name||!object->AsGeometry())return;
 std::string_view label(name);
 if(!label.starts_with("DWL_"))return;
 const bool show=ShowBody(label,hand)&&((label.find("EmbeddedFlame")==label.npos&&!label.ends_with("Flamewarmcore"))||lit);
 if(object->GetAppCulled()==show)object->SetAppCulled(!show);
}
}
