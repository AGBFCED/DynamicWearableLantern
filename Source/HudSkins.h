#pragma once
#include "HudTheme.h"
#include "State.h"
namespace dwl {
inline HudTheme HudThemeFor(int style,const HudTheme& custom){
 if(style==CustomHud)return custom;
 HudTheme h;h.width=210;h.height=34;h.padding=20;h.barY=21;
 h.scale=custom.scale;h.title=custom.title;h.on=custom.on;h.off=custom.off;
 if(style==NordicHud){
  h.width=224;h.height=37;h.barY=22;h.barHeight=8;h.padding=24;
  h.card={0,0,0,153};h.frame={174,174,174,176};
  h.track={22,21,18,214};h.fill={121,87,46,255};h.warning={158,63,43,255};h.label={235,236,233,255};
 }else{
  h.barHeight=8;h.card={3,4,5,194};h.frame={164,158,143,228};
  h.track={38,32,23,220};h.fill={205,140,60,255};h.warning={212,79,47,255};h.label={238,229,207,255};
 }
 return h;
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
 const float y=static_cast<float>(h.barY),bot=y+h.barHeight,mid=(bot+y)*.5f;
 const auto fill=fraction<.30f?h.warning:h.fill;
 const auto trace=[&](float x,float c,float r,HudColor color){
  for(int i=-static_cast<int>(r);i<static_cast<int>(r);++i){
   const float q=r-std::abs(i+.5f);
   rect(x-q,c+i,x+q,c+i+1,color,0);
  }
 };
 if(nord){
  // Original interpretation of the reference HUD's shallow chamfer and
  // muted silver frame, without installing or copying its SWF.
  for(int i=-3;i<h.barHeight+3;++i){
   const float taper=std::min(6.f,std::abs(i-(h.barHeight-1)*.5f));
   rect(a-8+taper,y+i,b+8-taper,y+i+1,h.card,0);
  }
  rect(a-2,y-2,b+2,y-1,h.frame,0);
  rect(a-2,bot+1,b+2,bot+2,Shade(h.frame,.70f),0);
  rect(a,y,b,bot,h.track,0);
  trace(a-10,mid,4,h.frame);
  trace(a-10,mid,2,h.card);
  rect(b+4,mid-2,b+5,mid+2,Shade(h.frame,.80f),0);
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
   const float step=nord?(j<2?1.22f:(j>=h.barHeight-2?.78f:1.f)):(1.24f-.48f*j/(h.barHeight-1.f));
   rect(a,y+j,fx,y+j+1,Shade(fill,step),0);
  }
 }
 // Original oil-flask glyph, warm when lit; separate from the base HUD assets.
 rect(13,2,17,5,h.frame,0);
 rect(11,5,19,15,h.frame,nord?0.f:2.f);
 rect(12,6,18,14,h.card,1);
 rect(13,9,17,13,lit?fill:h.track,1);
}
}
