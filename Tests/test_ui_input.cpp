#include "UIInput.h"
#include "State.h"
#include <vector>
#include <string>
#include <cassert>
#include <iostream>
using namespace dwl;
using namespace dwl::uiinput;
enum class Context { kGameplay,kMenuMode,kConsole,kItemMenu,kInventory,kDebugText,kFavorites,
 kMap,kStats,kCursor,kBook,kJournal,kLockpicking };
struct Map {
 int textEntryCount=0;
 bool ignoreKeyboardMouse=false;
 std::vector<Context> contextPriorityStack{Context::kGameplay};
};
struct Explorer {
 bool ready=true,open=false;
 bool IsDataReady(){return ready;}
 bool IsMenuOpen(){assert(ready);return open;}
};
struct Prisma {bool focus=false;bool HasAnyActiveFocus(){return focus;}};
bool dmenuOpen=false;
bool dmenu(){return dmenuOpen;}
int main(){
 Settings settings;settings.autoRefill=false;
 settings.hotkey=24;settings.transferKey=26;settings.refillKey=27;
 Map map; Explorer explorer; Prisma prisma;
 auto blocked=[&](bool menu=false){
  Focus f;f.menu=menu;ObserveControls(f,&map);ObserveOverlays(f,&explorer,&prisma,dmenu);return f.blocked();
 };
 assert(!blocked());
 // Use runtime strings so that the check also covers optimized comparisons.
 for(auto name:{"InventoryMenu","MagicMenu","SearchMenu"}){
  std::string buffer=std::string(name)+"!";
  auto exact=std::string_view(buffer).substr(0,buffer.size()-1);
  for(auto candidate:{exact,std::string_view(buffer)}){
   HudVisibility snapshot;
   snapshot.observe(candidate,SearchScreen(candidate));
   for(int key:{24,26,27}){
    auto action=KeyAction(settings,key);
    assert(action!=Binding::None);
    Boundary gate;
    assert(gate.accepts(gate.stamp(),blocked(snapshot.blocked))==(candidate!=exact));
   }
  }
 }
 for(auto field:{&Focus::menu,&Focus::paused,&Focus::closing,&Focus::text,&Focus::ignored,
    &Focus::context,&Focus::frozen,&Focus::framework,&Focus::modex,&Focus::prisma,&Focus::dmenu}){
  Focus f;f.*field=true;assert(f.blocked());
 }
 for(auto name:{"InventoryMenu","MagicMenu","BarterMenu","ContainerMenu","Book Menu",
  "Crafting Menu","Console","FavoritesMenu","Journal Menu","MapMenu","TweenMenu","Dialogue Menu",
  "CustomMenu","ModexMenu","Modex","SearchMenu","TextEntryMenu","PrismaUI_FocusMenu"}){
  HudVisibility stack;stack.observe("HUD Menu",true);stack.observe(name,SearchScreen(name));
  assert(blocked(stack.blocked));
 }
 for(auto state:{Context::kMenuMode,Context::kInventory,Context::kItemMenu,Context::kMap,
    Context::kDebugText,Context::kCursor,Context::kConsole,Context::kBook,Context::kJournal}){
  map.contextPriorityStack.push_back(state);assert(blocked());map.contextPriorityStack.pop_back();
 }
 map.ignoreKeyboardMouse=true;assert(blocked());map.ignoreKeyboardMouse=false;
 map.textEntryCount=2;assert(blocked());map.textEntryCount=1;assert(blocked());
 explorer.open=true;map.textEntryCount=0;assert(blocked());
 prisma.focus=true;explorer.open=false;assert(blocked());
 dmenuOpen=true;prisma.focus=false;assert(blocked());
 dmenuOpen=false;assert(!blocked());
 explorer.ready=false;assert(!blocked());explorer.ready=true;
 Focus optional;
 ObserveOverlays(optional,(Explorer*)nullptr,(Prisma*)nullptr,(bool(*)())nullptr);
 assert(!optional.blocked()&&!SupportsFocus(0x01010000)&&SupportsFocus(0x01030000));
 for(int key:{24,26,27}){
  assert(KeyAction(settings,key)!=Binding::None);
  Boundary flow;
  auto old=flow.stamp();
  assert(flow.accepts(old,false));
  flow.interrupt(); // inventory opened and closed between ticks
  assert(!flow.accepts(old,false)&&flow.discard(false));
  old=flow.stamp();
  explorer.open=true;
  assert(!flow.accepts(old,blocked())&&flow.discard(blocked()));
  map.textEntryCount=1;explorer.open=false;
  assert(!flow.accepts(old,blocked())&&flow.discard(blocked()));
  map.textEntryCount=0;
  assert(!flow.accepts(old,blocked())&&!flow.discard(blocked()));
  assert(flow.accepts(flow.stamp(),blocked()));
 }
 std::cout<<"PASS UI input: 3 shortcuts, 18 screens, unpaused text, nested focus, Modex, Prisma, dMenu, stale tasks\n";
}
