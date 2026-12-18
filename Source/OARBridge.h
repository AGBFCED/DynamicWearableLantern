#pragma once
#include <atomic>
#include "OAR/OpenAnimationReplacerAPI-Conditions.h"
// The public OAR conditions SDK is built in the plugin's single translation unit.
OAR_API::Conditions::IConditionsInterface* g_oarConditionsInterface=nullptr;
#include "OAR/OpenAnimationReplacer-ConditionTypes.cpp"

namespace dwl::oar {
inline std::atomic_bool ready{false},native{false};
inline std::atomic_uint flags{0};
enum Flag:unsigned { InHand=1,Moving=2 };
template<unsigned Which>
class Condition final: public ::Conditions::CustomCondition {
public:
 static constexpr const char* label=Which==InHand?"DWL_IsHandLantern":"DWL_IsTransferringLantern";
 ::Conditions::ConditionAPIVersion GetConditionAPIVersion()const override{return ::Conditions::ConditionAPIVersion::V3;}
 RE::BSString GetName()const override{return label;}
 RE::BSString GetDescription()const override{
  return Which==InHand?"The player carries a DWL lantern in the left hand.":"The player is taking or hanging a DWL lantern.";
 }
 REL::Version GetRequiredVersion()const override{return REL::Version{DWL_VERSION};}
 RE::BSString GetRequiredPluginName()const override{return "DWL";}
 RE::BSString GetRequiredPluginAuthor()const override{return "DWL";}
 bool EvaluateImpl(RE::TESObjectREFR* ref,RE::hkbClipGenerator*,void*)const override{
  return ref&&ref->GetFormID()==0x14&&(flags.load(std::memory_order_acquire)&Which)!=0;
 }
};
inline void Connect(){
 using namespace OAR_API::Conditions;
 auto* library=GetModuleHandleW(L"OpenAnimationReplacer.dll");
 if(!library||g_oarConditionsInterface)return;
 auto request=reinterpret_cast<_RequestPluginAPI_Conditions>(GetProcAddress(library,"RequestPluginAPI_Conditions"));
 if(!request)return;
 constexpr REL::Version version{DWL_VERSION};
 auto* api=request(InterfaceVersion::V3,"DWL",version);
 if(!api)return;
 g_oarConditionsInterface=api;
 const auto hand=api->AddCustomCondition(SKSE::GetPluginHandle(),"DWL",version,
  Condition<InHand>::label,::Conditions::CustomCondition::GetFactory<Condition<InHand>>());
 const auto transfer=api->AddCustomCondition(SKSE::GetPluginHandle(),"DWL",version,
  Condition<Moving>::label,::Conditions::CustomCondition::GetFactory<Condition<Moving>>());
 ready.store(hand==APIResult::OK&&transfer==APIResult::OK);
}
}
