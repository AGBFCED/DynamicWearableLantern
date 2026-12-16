#include "LanternCue.h"
#include "HudSkins.h"
#include <cassert>
#include <iostream>
using namespace dwl;
static_assert(ManualHudOffOpacity(4000,4000)==1.f&&ManualHudOffOpacity(3000,4000)==.75f&&ManualHudOffOpacity(2000,4000)==.5f&&ManualHudOffOpacity(1000,4000)==.25f&&ManualHudOffOpacity(0,4000)==0.f);
static_assert(EventOpacity(170)==.15625f);
int main(){
 Settings s;int samples=0;
 for(int seconds=1;seconds<=30;++seconds)for(int mode:{EventOnly,WhileLit,Always,Off}){
  s.hudSeconds=seconds;s.hudMode=mode;const auto dt=HudDisplayDurationMs(s);
  assert(dt==1000*seconds);
  for(int i=0;i<=4;++i){
   auto alpha=FuelHudOpacity(s,true,true,false,0,dt*(4-i)/4,dt);
   assert(alpha==(mode==Always?1.f:mode==Off?0.f:1.f-.25f*i));++samples;
  }
 }
 for(int skin:{VanillaHud,NordicHud})for(int size:{30,100,250})for(int height:{25,100,300}){
  const auto t=ResizeFuelGauge(HudThemeFor(skin),size,height);const auto x=FuelNumberSlot(skin,t);
  assert(x.right==(skin==NordicHud?t.width-4.f:t.width-t.padding+9.f)-4.f&&x.bottom==t.barY-4.f);
 }
 std::cout<<"PASS "<<samples<<" constant-speed fade samples and 18 HUD-right-inset cases\n";
}
