#pragma once
#include <RE/Skyrim.h>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace dwl {
inline std::size_t InstallMerchantOil(std::string_view plugin){
 auto* data=RE::TESDataHandler::GetSingleton();
 if(!data)return 0;
 auto* dwlStock=data->LookupForm<RE::TESLevItem>(0x815,plugin);
 auto* misc=RE::TESForm::LookupByID<RE::TESLevItem>(0x09AF0A);
 auto* gold=RE::TESForm::LookupByID<RE::TESLevItem>(0x072AE7);
 auto* excludeGeneral=RE::TESForm::LookupByID<RE::BGSListForm>(0x06CB48);
 auto* excludeLucan=RE::TESForm::LookupByID<RE::BGSListForm>(0x0B9C1F);
 if(!dwlStock||!misc)return 0;
 const auto* cupboard=data->LookupForm<RE::TESObjectCONT>(0x024CA4,"Skyrim.esm");
 const auto* personal=data->LookupForm<RE::TESObjectCONT>(0x09AF19,"Skyrim.esm");
 const auto* noRespawn=data->LookupForm<RE::TESObjectCONT>(0x03C361,"Dragonborn.esm");
 std::size_t stocked=0;
 for(auto* faction:data->GetFormArray<RE::TESFaction>()){
  if(!faction||!faction->IsVendor())continue;
  const auto& vendor=faction->vendorData;
  auto* form=vendor.merchantContainer?vendor.merchantContainer->GetBaseObject():nullptr;
  auto* chest=form?form->As<RE::TESObjectCONT>():nullptr;
  if(!chest||chest==cupboard||chest==personal||chest==noRespawn||!chest->numContainerObjects||!chest->containerObjects)continue;
  const auto isGeneralList=(excludeGeneral&&vendor.vendorSellBuyList==excludeGeneral)||(excludeLucan&&vendor.vendorSellBuyList==excludeLucan);
  if(chest->CountObjectsInContainer(misc)<=0&&!(gold&&isGeneralList&&vendor.vendorValues.notBuySell&&chest->CountObjectsInContainer(gold)>0))continue;
  if(chest->CountObjectsInContainer(dwlStock)>0||!chest->AddObjectToContainer(dwlStock,1,nullptr))continue;
  // No extra metadata (COED) on runtime leveled entries. Clear only our new entry.
  for(std::uint32_t index=0;index<chest->numContainerObjects;++index){
   auto* entry=chest->containerObjects[index];
   if(!entry||entry->obj!=dwlStock)continue;
   delete entry->itemExtra;entry->itemExtra=nullptr;
   ++stocked;break;
  }
 }
 return stocked;
}
}
