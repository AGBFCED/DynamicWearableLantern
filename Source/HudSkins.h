#pragma once
#include "HudTheme.h"
#include "State.h"
namespace dwl {
inline HudTheme HudThemeFor(int style,const HudTheme& custom){
 if(style==CustomHud)return custom;
 HudTheme h;h.width=210;h.height=34;h.padding=20;h.barY=21;
 h.scale=custom.scale;h.title=custom.title;h.on=custom.on;h.off=custom.off;
 if(style==NordicHud){
  // Photo reference: broad steel-grey inset with a near-black bevel.
  h.width=224;h.height=37;h.barY=22;h.barHeight=8;h.padding=24;
  h.card={8,4,5,249};h.frame={32,26,28,255};
  h.track={38,38,38,247};h.fill={123,123,123,255};h.warning=h.fill;h.label={222,222,222,255};
 }else{
  h.barHeight=8;h.card={3,4,5,194};h.frame={164,158,143,228};
  h.track={38,32,23,220};h.fill={205,140,60,255};h.warning={212,79,47,255};h.label={238,229,207,255};
 }
 return h;
}
inline HudTheme ResizeFuelGauge(HudTheme h,int length,int height){
 const int inset=std::max(h.padding,h.border+1);
 const int inner=std::max(1,h.width-2*inset);
 const int baseHeight=std::max(1,h.barHeight);
 h.width=2*inset+std::max(16,(inner*std::clamp(length,30,250)+50)/100);
 h.barHeight=std::clamp((baseHeight*std::clamp(height,25,300)+50)/100,1,120);
 h.height+=h.barHeight-baseHeight;
 return h;
}
inline float HudScaleFactor(int fromMenu,int styleScale){
 return std::clamp(fromMenu,25,200)*.01f*std::clamp(styleScale,50,180)*.01f;
}
inline std::string HudReadout(bool name,bool percent,const HudTheme& t,bool lit,unsigned fuel){
 std::string r;
 if(name)r=t.title+" "+(lit?t.on:t.off);
 if(percent){
  if(!r.empty())r+="  ";
  r+=std::to_string(std::min(fuel,100u))+"%";
 }
 return r;
}
inline HudColor Shade(HudColor a,float f){
 auto x=[&](int c){return std::clamp(static_cast<int>(c*f),0,255);};
 return {x(a.r),x(a.g),x(a.b),a.a};
}
// Presets draw their own texture-free bar + icon. Rect spans are consumed by
// the existing SKSE Menu Framework renderer and can also be tested offline.
template<class Rect>
void PaintPresetFuel(int style,const HudTheme& h,float fraction,bool lit,Rect rect){
 const bool nord=style==NordicHud;
 const float w=static_cast<float>(h.width),a=static_cast<float>(h.padding),b=w-a;
 const float y=static_cast<float>(h.barY),bot=y+h.barHeight;
 const auto fill=fraction<.30f?h.warning:h.fill;
 const float f=std::clamp(fraction,0.f,1.f);
 const float fx=a+(b-a)*f;
 // Draw the bezel only behind the live portion. Once fuel is spent,
 // there is no empty black or grey track underneath the missing fill.
 const auto span=[&](float x,float yy,float q,float zz,HudColor ink,float rounding=0){
  const auto capped=std::min(q,f==1.f?w:fx);
  if(zz>yy&&capped>x)rect(x,yy,capped,zz,ink,rounding);
 };
 if(f>0.f){
  if(nord){
   for(int j=-3;j<h.barHeight+3;++j){
    const float peak=(h.barHeight-1)*.5f;
    const float edge=std::min(a-3.f,4.f+std::abs(j-peak)*.85f);
    const int rgb=j==-3?22:(j==-2||j==h.barHeight+1?10:5);
    const HudColor ink{rgb,rgb==22?15:4,rgb==22?16:5,250};
    span(edge,y+j,w-edge,y+j+1,ink);
   }
   span(a-2,y-1,b+2,bot+1,{67,66,66,255});
   constexpr int band[]={55,95,96,104,112,120,125,132,137,132,111,119,115,114,111,100,93,91,94,87};
   for(int j=0;j<h.barHeight;j++){
    const auto gray=band[((2*j+1)*20)/(2*h.barHeight)];
    span(a,y+j,fx,y+j+1,{gray,gray,gray,255});
   }
  }else{
   span(a-9,y-3,b+9,bot+3,h.card,2);
   span(a-2,y-1,b+2,bot+1,Shade(h.frame,.60f),1);
   for(int i=0;i<h.barHeight;i++){
    const auto c=Shade(h.frame,(i*2<h.barHeight?1.f:.72f));
    const float q=5.5f-std::abs((i+.5f)*8.f/h.barHeight-4.f);
    span(a-5-q,y+i,a-3,y+i+1,c);
    if(f==1.f)span(b+3,y+i,b+5+q,y+i+1,c);
    const float step=1.24f-.48f*i/std::max(1.f,h.barHeight-1.f);
    span(a,y+i,fx,y+i+1,Shade(fill,step));
   }
   span(a-1,y-2,b+1,y-1,h.frame);
   span(a-1,bot+1,b+1,bot+2,Shade(h.frame,.57f));
  }
 }
 if(nord)return;
 // Original oil-flask glyph, warm when lit; separate from the base HUD assets.
 rect(13,2,17,5,h.frame,0);
 rect(11,5,19,15,h.frame,2.f);
 rect(12,6,18,14,h.card,1);
 rect(13,9,17,13,lit?fill:h.track,1);
}
}
