#include "HudSkins.h"
#include <cassert>
#include <iostream>
using namespace dwl;
int main(){int cases=0;for(int style:{VanillaHud,NordicHud,CustomHud})for(int w:{30,100,250})for(int h:{25,100,300}){
 auto t=ResizeFuelGauge(HudThemeFor(style,{}),w,h);if(style==CustomHud)t=ReserveCustomHudHeader(t);
 const auto num=FuelNumberSlot(style,t,true),off=FuelNumberSlot(style,t,false);
 assert(off.layoutWidth==t.width&&num.layoutWidth>=num.right&&num.right>num.x);
 assert(std::abs((num.y+num.bottom)*.5f-(t.barY+t.barHeight*.5f))<.001f);
 assert(num.x>(style==NordicHud?t.width-4.f:style==VanillaHud?t.width-t.padding+10.5f:t.width-std::max(t.padding,t.border+1)));
 assert(HudReadout(false,true,t,false,97)=="97%"&&HudReadout(false,false,t,false,97).empty());
 for(float f:{0.f,.01f,.5f,.97f,1.f}){
  ++cases;if(style!=NordicHud)continue;
  auto m=BuildNordicMeter(t,f);int caps=0,rails=0,bands=0;
  PaintNordicFuel(t,m,[](float,float,float,float,HudColor,float){assert(false);},[&](MeterPoint tip,MeterPoint a,MeterPoint b,HudColor c){
   assert((tip.x<m.left||tip.x>m.right)&&a.x==b.x&&c.r==c.g&&c.r<35);++caps;
  },[&](float x,float y,float x2,float y2,HudColor a,HudColor b){
   assert(x==m.left&&y2>y);
   if(y<m.top||y>=m.bottom){assert(x2==m.right&&a.r==a.g&&b.r==b.g);++rails;}
   else {assert(x2==m.clipX&&x2<=m.right&&y2<=m.bottom&&a.r!=a.g&&b.r!=b.g);++bands;}
  });assert(caps==4&&rails==2&&bands==(f>0.f?5:0));
 }
}std::cout<<"PASS "<<cases<<" HUD geometry, amount, metallic bands, numeric slots and toggles\n";}
