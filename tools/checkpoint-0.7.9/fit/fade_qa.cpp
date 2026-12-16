#include "LanternCue.h"
#include <cassert>
#include <iostream>
using namespace dwl;
static_assert(HudDisplayDurationMs(Settings{.hudSeconds=1})==1000);
static_assert(HudDisplayDurationMs(Settings{.hudSeconds=30})==30000);
static_assert(ManualHudOffOpacity(500,1000)==.5f&&ManualHudOffOpacity(2500,5000)==.5f&&ManualHudOffOpacity(15000,30000)==.5f);
static_assert(ManualHudOffOpacity(1,0)==0.f);
static_assert(FuelHudOpacity(Settings{.hudMode=EventOnly,.hudSeconds=30},true,true,false,0,500,1000)==.5f);
static_assert(FuelHudOpacity(Settings{.hudMode=EventOnly,.hudSeconds=30},true,true,true,340,0,0)==.5f);
static_assert(FuelHudOpacity(Settings{.hudMode=WhileLit},true,true,false,0,0,5000)==0.f);
int main(){
 int count=0;
 for(int seconds=1;seconds<=30;++seconds){
  Settings s;s.hudSeconds=seconds;
  const auto length=HudDisplayDurationMs(s);assert(length==seconds*1000);
  for(int mode:{WhileLit,EventOnly,Always,Off}){
   s.hudMode=mode;const float start=FuelHudOpacity(s,true,true,false,0,length,length),half=FuelHudOpacity(s,true,true,false,0,length/2,length),end=FuelHudOpacity(s,true,true,false,0,0,length);
   assert(start==(mode==Off?0:1)&&half==(mode==Off?0:mode==Always?1:.5f)&&end==(mode==Always?1:0));++count;
  }
 }
 std::cout<<"PASS "<<count<<" HUD fade configurations, 1–30 seconds, unchanged event tail\n";
}
