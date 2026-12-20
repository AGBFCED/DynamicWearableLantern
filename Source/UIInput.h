#pragma once
#include "HudVisibility.h"
#include <atomic>
#include <cstdint>
namespace dwl::uiinput {
// Menus own keyboard input even if another plugin removes the pause flag.
// Passive HUD elements and the player's normal game context are not menus.
struct Focus {
 bool menu=false, paused=false, closing=false, text=false, ignored=false;
 bool context=false, frozen=false, framework=false, modex=false, prisma=false, dmenu=false;
 constexpr bool blocked()const{
  return menu||paused||closing||text||ignored||context||frozen||framework||modex||prisma||dmenu;
 }
};
template<class Context> constexpr bool IsMenuContext(Context context){
 switch(context){
 case Context::kMenuMode:case Context::kConsole:case Context::kItemMenu:
 case Context::kInventory:case Context::kDebugText:case Context::kFavorites:
 case Context::kMap:case Context::kStats:case Context::kCursor:case Context::kBook:
 case Context::kJournal:case Context::kLockpicking:return true;
 default:return false;
 }
}
constexpr bool SupportsFocus(std::uint32_t version){return version>=0x01020000u;}
template<class Controls> void ObserveControls(Focus& f,const Controls* controls){
 if(!controls)return;
 f.text=controls->textEntryCount>0;
 f.ignored=controls->ignoreKeyboardMouse;
 const auto& contexts=controls->contextPriorityStack;
 if(!contexts.empty())f.context=IsMenuContext(contexts.back());
}
inline bool SearchScreen(std::string_view name){
 return name=="Modex"||name=="ModexMenu"||name=="SearchMenu"||
        name=="TextEntryMenu"||name=="Text Entry Menu"||name=="PrismaUI_FocusMenu";
}
template<class Modex,class Prisma,class Menu>
void ObserveOverlays(Focus& f,Modex* modex,Prisma* prisma,Menu dmenu){
 f.modex=modex&&modex->IsDataReady()&&modex->IsMenuOpen();
 f.prisma=prisma&&prisma->HasAnyActiveFocus();
 f.dmenu=dmenu&&dmenu();
}
// A queued command from before a menu opened must not be applied after it closes.
struct Boundary {
 using Ticket=std::uint64_t;
 std::atomic<Ticket> serial{0};
 bool lastBlocked=false;
 Ticket handled=0; // Game thread only.
 Ticket stamp()const{return serial.load(std::memory_order_acquire);}
 void interrupt(){serial.fetch_add(1,std::memory_order_release);}
 bool accepts(Ticket t,bool blocked)const{return !blocked&&t==stamp();}
 bool discard(bool blocked){
  if(blocked&&!lastBlocked)interrupt();
  lastBlocked=blocked;
  const auto now=stamp();
  const bool changed=now!=handled;
  handled=now;
  return blocked||changed;
 }
};
}
