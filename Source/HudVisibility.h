#pragma once
#include <string_view>

namespace dwl {
// One snapshot per game tick. Opening a menu invalidates it immediately.
// Never infer that gameplay resumed from a single close in a stack of menus.
struct HudVisibility {
 bool hud=false, blocked=false;
 void observe(std::string_view name,bool interactive){
  if(name=="HUD Menu"){hud=true;return;}
  if(name=="Cursor Menu"||name=="Fader Menu"||name=="Overlay Menu"||name=="Kinect Menu")return;
  if(interactive){blocked=true;return;}
  // Also cover unpaused variants whose menu flags were changed by other mods.
  constexpr std::string_view screens[]={
   "Loading Menu","Main Menu","TitleSequence Menu","Console","Console Native UI Menu",
   "Dialogue Menu","DialogueMenu","TweenMenu","Journal Menu","MapMenu","StatsMenu",
   "InventoryMenu","MagicMenu","FavoritesMenu","ContainerMenu","BarterMenu","GiftMenu",
   "Book Menu","Crafting Menu","Sleep/Wait Menu","MessageBoxMenu","Lockpicking Menu",
   "LevelUp Menu","Training Menu","Tutorial Menu","RaceSex Menu","Mod Manager Menu",
   "Creation Club Menu","Credits Menu","SafeZoneMenu","CustomMenu"
  };
  for(auto screen:screens)if(name==screen){blocked=true;return;}
 }
 bool visible(bool showing,bool closing,bool paused,bool preview)const{
  return showing&&hud&&!closing&&!blocked&&(!paused||preview);
 }
};
}
