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
constexpr int kHeldArmPosition=3,kHeldActionPosition=4;
}
