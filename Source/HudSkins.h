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
  h.width=708;h.height=52;h.barY=25;h.barHeight=20;h.padding=22;
  h.card={8,4,5,249};h.frame={32,26,28,255};
  h.track={38,38,38,247};h.fill={123,123,123,255};h.warning=h.fill;h.label={222,222,222,255};
 }else{
  h.barHeight=8;h.card={3,4,5,194};h.frame={164,158,143,228};
  h.track={38,32,23,220};h.fill={205,140,60,255};h.warning={212,79,47,255};h.label={238,229,207,255};
 }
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
 if(nord){
  // Reference measured grey gradient (top steel glint, brighter horizontal
  // ridge, darker lower bevel). No gold, diamond glyph, or bottle overlay.
  for(int j=-5;j<h.barHeight+6;j++){
   const float peak=(h.barHeight-1)*.5f;
   const float edge=4.f+std::abs(j-peak)*.85f;
   const int rgb=j==-5?22:(j==-4||j==h.barHeight+4?10:5);
   const HudColor ink{rgb,rgb==22?15:4,rgb==22?16:5,250};
   rect(edge,y+j,w-edge,y+j+1,ink,0);
  }
  rect(a-2,y-1,b+2,bot+1,{67,66,66,255},0);
  rect(a,y,b,bot,h.track,0);
  const float filled=a+(b-a)*std::clamp(fraction,0.f,1.f);
  constexpr int band[]={55,95,96,104,112,120,125,132,137,132,111,119,115,114,111,100,93,91,94,87};
  if(filled>a)for(int j=0;j<h.barHeight;j++){
   const auto grey=band[j];
   rect(a,y+j,filled,y+j+1,{grey,grey,grey,255},0);
   // Inset edges darken a few pixels like the sides of the reference bar.
   const float l=std::min(4.f,filled-a);
   rect(a,y+j,a+l,y+j+1,{grey*73/100,grey*73/100,grey*73/100,255},0);
   if(filled==b&&filled-a>10.f)
    rect(b-4,y+j,b,y+j+1,{grey*81/100,grey*81/100,grey*81/100,255},0);
  }
  return;
 }else{
  // Dark inset, tapered steel ends and a colored attribute-style fill.
  rect(a-9,y-3,b+9,bot+3,h.card,2);
  rect(a-2,y-1,b+2,bot+1,Shade(h.frame,.60f),1);
  rect(a,y,b,bot,h.track,1);
  for(int i=0;i<8;++i){
   const auto c=Shade(h.frame,(i<4?1.f:.72f));
   const float q=5.5f-std::abs(i-3.5f);
   rect(a-5-q,y+i,a-3,y+i+1,c,0);
   rect(b+3,y+i,b+5+q,y+i+1,c,0);
  }
  rect(a-1,y-2,b+1,y-1,h.frame,0);
  rect(a-1,bot+1,b+1,bot+2,Shade(h.frame,.57f),0);
 }
 const float fx=a+(b-a)*std::clamp(fraction,0.f,1.f);
 if(fx>a){
  for(int j=0;j<h.barHeight;j++){
   const float step=1.24f-.48f*j/(h.barHeight-1.f);
   rect(a,y+j,fx,y+j+1,Shade(fill,step),0);
  }
 }
 // Original oil-flask glyph, warm when lit; separate from the base HUD assets.
 rect(13,2,17,5,h.frame,0);
 rect(11,5,19,15,h.frame,2.f);
 rect(12,6,18,14,h.card,1);
 rect(13,9,17,13,lit?fill:h.track,1);
}
}
