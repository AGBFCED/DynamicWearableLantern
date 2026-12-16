#include "HudSkins.h"
#include <cassert>
#include <iostream>
using namespace dwl;
int main(){
 int cases=0;
 auto h=HudThemeFor(NordicHud,{});
 assert(h.width==224&&h.barHeight==8);
 for(auto w:{30,100,250})for(auto z:{25,100,300}){
  auto style=ResizeFuelGauge(h,w,z);auto q=BuildNordicMeter(style,0);
  for(float f:{0.f,.01f,.25f,.5f,.96f,1.f}){
   auto m=BuildNordicMeter(style,f);
   for(int j=0;j<6;++j)assert(m.frame[j].x==q.frame[j].x&&m.frame[j].y==q.frame[j].y);
   int caps=0,rails=0,fills=0,icon=0;
   auto rect=[&](float a,float b,float c,float d,HudColor,float){assert(a<c&&b<d);++rails;};
   PaintNordicFuel(style,m,rect,[&](MeterPoint t,MeterPoint a,MeterPoint b,HudColor){
    assert(t.x<m.left||t.x>m.right);assert(a.x==b.x);++caps;
   },[&](float a,float b,float c,float d,HudColor x,HudColor y){
    assert(a==m.left&&b==m.top&&c<=m.right+1e-4f&&d==m.bottom&&x.r>y.r);
    assert(std::abs((c-a)/(m.right-m.left)-f)<.0001f);++fills;
   });
   assert(caps==2&&rails==4&&fills==(f>0));
   PaintHudFlask(style,7,2,false,true,[&](float a,float b,float c,float d,HudColor,float){assert(a<c&&b<d&&d<q.frame[1].y);++icon;});
   assert(icon==10);
   auto v=ResizeFuelGauge(HudThemeFor(VanillaHud,{}),w,z);int vf=0;
   PaintVanillaFuel(v,f,rect,[&](float a,float b,float c,float d,HudColor,HudColor){assert(c>a&&d>b);++vf;});assert(vf==(f>0));
   ++cases;
  }
 }
 HudTheme t;t.barY=8;auto moved=ReserveCustomHudHeader(t);assert(moved.barY==21&&moved.height==t.height+13);
 std::cout<<"PASS "<<cases<<" HUD cases: stationary caps/frame, rectangular fuel only, icon in header, Vanilla and Custom layout.\n";
}
