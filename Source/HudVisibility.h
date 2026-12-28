#pragma once
#include <string_view>
#include <algorithm>
#include <cstdint>

namespace dwl {
// One snapshot per game tick. Opening a menu invalidates it immediately.
// Never infer that gameplay resumed from a single close in a stack of menus.
// Only the draw callback advances the fade. Long loading stalls do not
// advance its clock, even if the loading menu closed before the stall.
struct HudReveal {
 static constexpr int holdMs=1600, fadeMs=950, resumeMs=360;
 std::uint64_t serial{};
 std::int64_t last=-1;
 int elapsed{};
 bool loading=true;
 float sample(std::int64_t now,std::uint64_t load,bool visible,float native){
  if(serial!=load){serial=load;loading=true;last=-1;elapsed=0;}
  if(!visible||!(native>0.f)){last=-1;elapsed=0;return 0.f;}
  const int dt=last<0?0:static_cast<int>(std::clamp<std::int64_t>(now-last,0,100));
  last=now;
  const int delay=loading?holdMs:0, ramp=loading?fadeMs:resumeMs;
  elapsed=std::min(delay+ramp,elapsed+dt);
  if(elapsed<=delay)return 0.f;
  const float t=float(elapsed-delay)/ramp;
  if(t>=1.f)loading=false;
  return std::min(native,t*t*(3.f-2.f*t));
 }
};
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
