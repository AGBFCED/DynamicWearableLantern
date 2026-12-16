#include "HudTheme.h"
#include "Flicker.h"
#include "State.h"
#include "LanternCue.h"
#include <cassert>
#include <iostream>
using namespace dwl;
int main(){
 static_assert(CrossedLowFuel(300,299,1000)&&!CrossedLowFuel(301,300,1000)&&!CrossedLowFuel(299,298,1000)&&CrossedLowFuel(1000,299,1000));
 HudTheme d=ParseHudTheme("");assert(d.width==190&&d.card.a==208&&!d.icon);
 auto a=ParseHudTheme("\xef\xbb\xbf[HUD]\r\nWidth=400\r\nFill=#4488CC80\nHeight=1\nBarY=99\nIcon=1\nTitle=Torch\nTextColor=broken\n");
 assert(a.width==400&&a.height==24&&a.fill.r==68&&a.fill.a==128&&a.barY==17&&a.icon&&a.title=="Torch"&&a.label.a==255);
 auto z=ParseHudTheme("[HUD]\nBorder=8\nHeight=24\nBarHeight=60\nBarY=169\nBackground=#223355\n");
 assert(z.barY>=z.border+1&&z.barY+z.barHeight<z.height-z.border&&z.card.a==255);
 float prev=FlameFlickerFactor(0),lo=2,hi=0;
 for(int i=0;i<12000;i++){float f=FlameFlickerFactor(i*.05);assert(f>=.905f&&f<=1.095f&&std::abs(f-prev)<.033f);assert(0.f*f==0.f&&.22f*f<f);prev=f;lo=std::min(lo,f);hi=std::max(hi,f);}
 assert(EventOpacity(1000)==1.f&&EventOpacity(350)>0.f&&EventOpacity(350)<1.f&&EventOpacity(0)==0.f);
 std::cout<<"HUD: strict crossing, no repeat below 30%, post-refill rearm, original fade; INI BOM, invalid colors and bounds. Flicker "<<lo<<".."<<hi<<" in 12,000 samples.\n";
}
