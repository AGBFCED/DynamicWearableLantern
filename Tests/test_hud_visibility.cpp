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
 dwl::HudReveal reveal;
 long long time=0;
 auto frame=[&](bool visible=true,float alpha=1.f,int ms=10,int epoch=1){
  return reveal.sample(time+=ms,epoch,visible,alpha);
 };
 for(int i=0;i<400;++i)assert(frame(false)==0.f);
 for(int i=0;i<600;++i)assert(frame(true,0.f)==0.f);
 assert(frame()==0.f&&frame(true,1.f,22000)==0.f);
 for(int i=0;i<150;++i)assert(frame()==0.f);
 float previous=0.f;
 for(int i=0;i<95;++i){
  const float opacity=frame();
  assert(opacity>previous&&opacity-previous<.017f);
  previous=opacity;
 }
 assert(previous==1.f&&frame()==1.f);
 assert(frame(true,.34f)==.34f&&frame(false)==0.f&&frame()==0.f);
 for(int i=0;i<36;++i)frame();
 assert(frame()==1.f);
 // A second load may complete without any intermediate draw calls.
 assert(frame(true,1.f,18000,2)==0.f);
 for(int i=0;i<170;++i)frame(true,1.f,10,2);
 assert(frame(true,1.f,10,2)>0.f);
 assert(frame(true,1.f,10,3)==0.f);
 std::puts("PASS native HUD alpha, blackout, stalled render, repeated loads, fade and menu resume");
 std::puts("PASS: HUD visibility, nested menus, no-pause menus, loading and preview.");
}
