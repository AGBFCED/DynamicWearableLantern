#pragma once
#include "State.h"
#include <cstdint>
namespace dwl {
inline constexpr std::uint32_t kHeldArmorLocal=0x830,kHeldAddonLocal=0x838;
// Encodes presentation separately; Session remains the same shared tank.
constexpr bool IsHeldKind(int id){return id>=kLanternKinds&&id<2*kLanternKinds;}
constexpr int HeldFamily(int id){return IsHeldKind(id)?id-kLanternKinds:id;}
constexpr bool ValidPresentation(int id){return ValidLanternKind(HeldFamily(id));}
constexpr std::uint32_t PresentationArmor(int id){
 return ValidPresentation(id)?(IsHeldKind(id)?kHeldArmorLocal+HeldFamily(id):lanternFamilies[id].armor):0u;
}
constexpr std::uint32_t PresentationAddon(int id){
 return ValidPresentation(id)?(IsHeldKind(id)?kHeldAddonLocal+HeldFamily(id):lanternFamilies[id].addon):0u;
}
constexpr int PresentationRig(int id){return IsHeldKind(id)?2:LanternRig(id);}
inline constexpr std::string_view kHeldGripName="DWL_Held_Grip";
constexpr bool IsHeldGripName(std::string_view n){
 if(n==kHeldGripName)return true;
 constexpr std::string_view prefix="hdtSSEPhysics_AutoRename_Armor_";
 if(!n.starts_with(prefix))return false;
 n.remove_prefix(prefix.size());
 if(n.size()!=9+kHeldGripName.size()||n[8]!=' '||n.substr(9)!=kHeldGripName)return false;
 for(unsigned i=0;i<8;++i){
  const auto ch=n[i];
  if(!((ch>='0'&&ch<='9')||(ch>='A'&&ch<='F')||(ch>='a'&&ch<='f')))return false;
 }
 return true;
}
constexpr int kHeldArmPosition=3,kHeldActionPosition=4;
constexpr int kQuickPosition=5,kTransferPosition=6;
}
