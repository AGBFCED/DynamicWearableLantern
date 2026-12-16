#include "HudSkins.h"
#include "HeldLantern.h"
#include <cassert>
#include <limits>
#include <iostream>
using namespace dwl;
static_assert(IsHeldGripName("DWL_Held_Grip"));
static_assert(IsHeldGripName("hdtSSEPhysics_AutoRename_Armor_09ABc789 DWL_Held_Grip"));
static_assert(!IsHeldGripName("hdtSSEPhysics_AutoRename_Armor_09ABc78Z DWL_Held_Grip"));
static_assert(!IsHeldGripName("hdtSSEPhysics_AutoRename_Armor_09ABc789 MY_DWL_Held_Grip"));
static_assert(!IsHeldGripName("DWL_Held_Grip_Extra"));
int main(){
 Settings s;s.hudStyle=2;s.hudX=45;s.hudLabel=false;s.hudLength=185;s.hudPercent=true;
 auto got=Normalize(s);s.hudStyle=VanillaHud;assert(got==s);
 static_assert(Always==0&&EventOnly==1&&Off==2&&WhileLit==3);
 int hudCases=0;
 for(int mode:{Always,EventOnly,Off,WhileLit})for(bool worn:{false,true})for(bool playable:{false,true})
 for(bool event:{false,true})for(bool lit:{false,true}){
   Settings d;d.hudMode=mode;
   assert(Normalize(d).hudMode==mode);
   assert(ShowHud(d,worn,playable,event,lit)==(worn&&playable&&(mode==Always||(mode==EventOnly&&event)||(mode==WhileLit&&lit))));
   ++hudCases;
 }
 std::cout<<"PASS "<<hudCases<<" HUD condition cases: legacy modes and while-lit auto-save index\n";
 int cases=0;
 for(int style:{VanillaHud,NordicHud})for(int l:{30,100,250})for(int h:{25,100,300}){
  auto t=ResizeFuelGauge(HudThemeFor(style),l,h);const auto n=FuelNumberSlot(style,t);
  assert(n.x>=0&&n.x<n.right&&n.right<=t.width&&n.y>=0&&n.bottom<=t.barY-4);
  if(style==NordicHud)assert(n.right==BuildNordicMeter(t,.97f).frame[3].x);
  else assert(n.right==t.width-t.padding+9.f);
  for(float f:{0.f,.01f,.30f,.97f,1.f,std::numeric_limits<float>::quiet_NaN()}){
   int caps=0,rails=0,strips=0;
   auto r=[](float x,float y,float x2,float y2,HudColor,float){assert(x2>x&&y2>y);};
   auto cap=[&](MeterPoint p,MeterPoint u,MeterPoint d,HudColor){++caps;assert(u.y<p.y&&d.y>p.y&&u.x==d.x&&p.x!=u.x);};
   auto gradient=[&](float x,float y,float x2,float y2,HudColor a,HudColor b){
    assert(x2>x&&y2>y);
    if(a.r==a.g&&b.r==b.g)++rails;
    else{assert(x2<=n.right);++strips;}
   };
   if(style==NordicHud)PaintNordicFuel(t,BuildNordicMeter(t,f),r,cap,gradient);
   else PaintVanillaFuel(t,f,r,cap,gradient);
   assert(caps==4&&rails==2&&strips==(f>0?(style==NordicHud?5:2):0));
   ++cases;
  }
 }
 std::cout<<"PASS "<<cases<<" HUD render layout cases, right edge above both bars, legacy settings migration, FSMP rename guards\n";
}
