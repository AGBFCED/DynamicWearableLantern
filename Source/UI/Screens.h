#pragma once
#include "../UIInput.h"
#include "ModexAPI.h"
#include "PrismaUI_API.h"

namespace dwl::uiinput {
// Skyrim 1.6.1130 introduced the Marketplace context before Favor.
static_assert(offsetof(RE::ControlMap,contextPriorityStack)==0x100+kRefDelta);
static_assert(offsetof(RE::ControlMap,textEntryCount)==0x120+kRefDelta);
static_assert(offsetof(RE::ControlMap,ignoreKeyboardMouse)==0x121+kRefDelta);
inline ModexAPI::IModexInterface001* explorer=nullptr;
inline PRISMA_UI_API::IVPrismaUI1* prisma=nullptr;
using OpenQuery=bool(*)();
inline OpenQuery dmenu=nullptr;

// Optional public APIs only. No injected input, memory offsets or additional masters.
inline void Connect(){
 if(!explorer&&GetModuleHandleW(L"Modex.dll")){
  ModexAPI::ModexMessage query{};
  if(auto* bus=SKSE::GetMessagingInterface()){
   bus->Dispatch(ModexAPI::ModexMessage::kMessage_QueryInterface,&query,sizeof(query),ModexAPI::ModexPluginName);
   if(query.GetApiFunction)
    explorer=static_cast<ModexAPI::IModexInterface001*>(query.GetApiFunction(1));
  }
 }
 // HasAnyActiveFocus was added to the V1 interface in PrismaUI 1.2.
 if(auto module=GetModuleHandleW(L"PrismaUI.dll");module&&!prisma){
  auto* info=reinterpret_cast<const SKSE::PluginVersionData*>(GetProcAddress(module,"SKSEPlugin_Version"));
  if(info&&info->dataVersion==SKSE::PluginVersionData::kVersion&&SupportsFocus(info->pluginVersion))
   prisma=PRISMA_UI_API::RequestPluginAPI<PRISMA_UI_API::IVPrismaUI1>();
 }
 if(auto library=GetModuleHandleW(L"dmenu.dll"))
  dmenu=reinterpret_cast<OpenQuery>(GetProcAddress(library,"dMenu_IsMenuOpen"));
}
inline bool IndependentWindow(){
 Focus state;
 ObserveOverlays(state,explorer,prisma,dmenu);
 return state.blocked();
}
inline bool OwnsKeyboard(bool settings,RE::UI* ui,const HudVisibility& stack){
 if(!ui||settings)return true;
 Focus f;
 f.menu=stack.blocked||ui->numItemMenus>0||ui->numApplicationMenus>0||ui->modal;
 f.closing=ui->closingAllMenus;
 f.paused=ui->GameIsPaused();
 if(f.blocked())return true;
 ObserveControls(f,RE::ControlMap::GetSingleton());
 if(auto* main=RE::Main::GetSingleton())f.frozen=main->freezeTime;
 f.framework=SKSEMenuFramework::IsAnyBlockingWindowOpened();
 return f.blocked()||IndependentWindow();
}
}
