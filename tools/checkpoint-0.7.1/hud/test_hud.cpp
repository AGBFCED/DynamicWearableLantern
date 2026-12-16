#include "HudSkins.h"
#include <cassert>
#include <cmath>
#include <iostream>
struct Span {float x,y,r,b;dwl::HudColor c;};
int main(){
 using namespace dwl;
 const auto h=HudThemeFor(NordicHud,HudTheme{});
 assert(h.width==708&&h.barHeight==20);
 for(float fraction:{0.f,.01f,.29f,.30f,.64f,.99f,1.f}){
  int bands=0;
  PaintPresetFuel(NordicHud,h,fraction,true,[&](float x,float y,float q,float b,HudColor c,float){
    assert(x>=0&&y>=0&&q>x&&b>y&&q<=h.width&&b<=h.height);
    if(x==h.padding&&b-y==1.f&&q-x>4.0f){
      assert(c.r==c.g&&c.g==c.b);
      assert(std::abs(q-x-fraction*(h.width-2*h.padding))<0.0002f);
      ++bands;
    }
  });
  assert(bands==(fraction>0?20:0));
 }
 assert(HudReadout(true,true,h,true,64)=="Lantern ON  64%");
 assert(HudReadout(false,true,h,true,64)=="64%");
 assert(HudReadout(true,false,h,false,64)=="Lantern OFF");
 assert(HudReadout(false,false,h,false,64).empty());
 Settings s; s.hudScale=999; assert(Normalize(s).hudScale==200);
 s.hudScale=0; assert(Normalize(s).hudScale==25);
 assert(std::abs(HudScaleFactor(50,150)-.75f)<.0001f);
 HudTheme old;assert(HudThemeFor(CustomHud,old).width==old.width);
 std::cout<<"Reference-grey Nordic geometry/fill, independent readouts (4 combinations), runtime scale clamp, and Custom retention verified.\n";
}
