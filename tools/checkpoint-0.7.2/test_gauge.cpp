#include "HudSkins.h"
#include <cassert>
#include <cmath>
#include <iostream>
int main(){
 using namespace dwl;
 HudTheme custom;
 const auto raw=HudThemeFor(NordicHud,custom);
 assert(raw.width==224&&raw.height==37&&raw.barHeight==8);
 const auto a=ResizeFuelGauge(raw,100,100);assert(a.width==224&&a.height==37&&a.barHeight==8);
 const auto b=ResizeFuelGauge(raw,150,100);assert(b.width==312&&b.barHeight==8&&b.height==37);
 const auto c=ResizeFuelGauge(raw,100,200);assert(c.width==224&&c.barHeight==16&&c.height==45);
 auto cfg=Settings{};cfg.hudLength=800;cfg.hudHeight=-1;cfg=Normalize(cfg);assert(cfg.hudLength==250&&cfg.hudHeight==25);
 for(int style:{NordicHud,VanillaHud})for(int L:{30,100,250})for(int H:{25,100,300}){
  const auto t=ResizeFuelGauge(HudThemeFor(style,custom),L,H);
  for(float f:{0.f,.02f,.20f,.5f,.95f,1.f}){
   const float right=t.padding+(t.width-2*t.padding)*f;
   int count=0,grayscale=0;
   PaintPresetFuel(style,t,f,true,[&](float x,float y,float r,float z,HudColor p,float){
    assert(x>=0&&r<=t.width&&x<r&&y>=0&&z<=t.height&&y<z);
    if(y<static_cast<float>(t.barY-4))return;
    assert(f==1.f||r<=right);
    if(p.r==p.g&&p.g==p.b)++grayscale;
    ++count;
   });
   assert((count==0)==(f==0));
   if(style==NordicHud&&f>0)assert(grayscale>=t.barHeight);
  }
 }
 assert(HudReadout(false,true,raw,true,50)=="50%");
 std::cout<<"108 preset render cases: independent length/height, exact 0.7.0 Nordic default, no pixels over depleted segment, and readout independent\n";
}
