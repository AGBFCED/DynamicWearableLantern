#include "HudSkins.h"
#include <cassert>
#include <iostream>
using namespace dwl;
static bool eq(float a,float b){return std::abs(a-b)<.0002f;}
int main(){
 auto base=HudThemeFor(NordicHud,{});assert(base.width==224&&base.barHeight==8);
 int n=0;
 for(int w:{30,100,250})for(int h:{25,100,300}){
  const auto theme=ResizeFuelGauge(base,w,h);
  assert(ResizeFuelGauge(base,w,100).width==theme.width&&ResizeFuelGauge(base,100,h).barHeight==theme.barHeight);
  auto q=BuildNordicMeter(theme,0);assert(q.count==0&&q.frame[0].y==q.frame[3].y);
  for(float f:{0.f,.01f,.5f,.97f,1.f}){
   auto z=BuildNordicMeter(theme,f);assert(f==0?z.count==0:z.count>=3&&z.count<=7);
   for(int i=0;i<6;i++)assert(eq(q.frame[i].x,z.frame[i].x)&&eq(q.frame[i].y,z.frame[i].y));
   float l=10000,r=-10000;
   for(int i=0;i<z.count;i++){
    auto p=z.fuel[i];l=std::min(l,p.x);r=std::max(r,p.x);
    float e=std::abs(p.y-z.interior[0].y)*(z.interior[1].x-z.interior[0].x)/(z.interior[0].y-z.interior[1].y);
    assert(p.x>=z.interior[0].x+e-.0002f&&p.x<=z.interior[3].x-e+.0002f);
   }
   if(f>0)assert(eq(l,q.interior[0].x)&&eq(r,z.clipX));
   if(f==1)assert(eq(r,q.interior[3].x));
   int fill=0,frame=0;
   PaintNordicScan(z,theme.frame,theme.fill,.25f,[&](float x,float y,float X,float Y,HudColor c,float){
    assert(x<X&&y<Y);if(c.r==c.g||c.r-c.g<30)++frame;
    else {++fill;assert(X<=z.clipX+1e-3f);}
   });
   assert(frame>0&&(fill>0)==(f>0));++n;
  }
 }
 std::cout<<"PASS "<<n<<" Nordic fill, fixed frame, dimensions and transparent scan cases\n";
}
