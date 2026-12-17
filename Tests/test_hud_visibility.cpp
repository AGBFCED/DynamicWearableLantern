#include "HudVisibility.h"
#include <cassert>
#include <cstdio>
using dwl::HudVisibility;

int main(){
 HudVisibility base;
 assert(!base.visible(true,false,false,false));
 base.observe("HUD Menu",true);
 for(auto name:{"Cursor Menu","Fader Menu","Overlay Menu","Kinect Menu"})base.observe(name,true);
 base.observe("Persistent passive HUD",false);
 assert(base.visible(true,false,false,false));
 assert(!base.visible(false,false,false,true));
 assert(!base.visible(true,true,false,true));
 assert(!base.visible(true,false,true,false));
 assert(base.visible(true,false,true,true));
 for(auto name:{"Loading Menu","Main Menu","Console","Dialogue Menu","TweenMenu","FavoritesMenu",
                "Journal Menu","MessageBoxMenu","MapMenu","InventoryMenu","CustomMenu","ContainerMenu",
                "Book Menu","BarterMenu","Crafting Menu","MagicMenu","Sleep/Wait Menu","StatsMenu"}){
  auto screen=base;
  screen.observe(name,false);
  for(bool preview:{false,true})for(bool paused:{false,true})
   assert(!screen.visible(true,false,paused,preview));
 }
 auto mod=base;
 mod.observe("Interactive mod window",true);
 assert(!mod.visible(true,false,false,true));
 // Rebuild after each transition, even if two menus closed in a different order.
 for(int stack:{0,1,3,2,0,2,3,1,0}){
  auto snapshot=base;
  if(stack&1)snapshot.observe("Loading Menu",false);
  if(stack&2)snapshot.observe("Dialogue Menu",false);
  assert(snapshot.visible(true,false,false,false)==(stack==0));
 }
 std::puts("PASS: HUD visibility, nested menus, no-pause menus, loading and preview.");
}
