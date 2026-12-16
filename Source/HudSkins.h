#pragma once
#include <array>
#include <cmath>
#include "HudTheme.h"
#include "State.h"
namespace dwl {
inline HudTheme HudThemeFor(int style,const HudTheme& custom){
 if(style==CustomHud)return custom;
 HudTheme h;h.width=210;h.height=34;h.padding=20;h.barY=21;
 h.scale=custom.scale;h.title=custom.title;h.on=custom.on;h.off=custom.off;
 if(style==NordicHud){
  // Fixed hexagonal bezel with gold contents and transparent empty area.
  h.width=224;h.height=37;h.barY=22;h.barHeight=8;h.padding=24;
  h.card={10,10,10,255};h.frame={49,49,49,255};
  h.track={38,38,38,0};h.fill={205,169,75,255};h.warning=h.fill;h.label={222,222,222,255};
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
struct MeterPoint{float x,y;};
struct NordicMeter {
 std::array<MeterPoint,6> frame{};
 float left{},right{},top{},bottom{},clipX{},rail{};
};
inline NordicMeter BuildNordicMeter(const HudTheme& h,float fraction){
 const float l=4.f,r=h.width-4.f,t=h.barY-2.f,b=h.barY+h.barHeight+2.f;
 const float mid=(t+b)*.5f,tip=std::min((r-l)*.22f,(b-t)*.72f),rail=std::min(1.8f,(b-t)*.24f);
 const float left=l+tip,right=r-tip;
 const float f=std::isfinite(fraction)?std::clamp(fraction,0.f,1.f):0.f;
 return {{MeterPoint{l,mid},{left,t},{right,t},{r,mid},{right,b},{left,b}},left,right,t+rail,b-rail,left+(right-left)*f,rail};
}
template<class Rect,class Cap,class Gradient>
void PaintNordicFuel(const HudTheme& h,const NordicMeter& m,Rect,Cap cap,Gradient gradient){
 const auto& a=m.frame;
 cap(a[0],a[1],a[5],h.card);cap(a[3],a[2],a[4],h.card);
 const float d=(m.left-a[0].x)*.25f;
 const auto facet=Shade(h.frame,.45f);
 cap({a[0].x+d,a[0].y},{m.left,m.top},{m.left,m.bottom},facet);
 cap({a[3].x-d,a[3].y},{m.right,m.top},{m.right,m.bottom},facet);
 gradient(m.left,a[1].y,m.right,m.top,{14,14,14,255},{52,52,52,255});
 gradient(m.left,m.bottom,m.right,a[4].y,{33,33,33,255},{7,7,7,255});
 if(m.clipX>m.left){
  constexpr float at[]={0.f,.19f,.38f,.52f,.77f,1.f};
  constexpr HudColor gold[]={{88,69,29,255},{159,126,52,255},{241,210,127,255},
    {226,187,87,255},{145,111,38,255},{76,58,23,255}};
  const float ht=m.bottom-m.top;
  for(int i=0;i<5;++i)gradient(m.left,m.top+at[i]*ht,m.clipX,m.top+at[i+1]*ht,gold[i],gold[i+1]);
 }
}
template<class Rect>
void PaintHudFlask(const HudTheme& h,float x,float y,bool lit,bool diamond,Rect rect){
 rect(x+2,y,x+6,y+3,h.frame,0);
 rect(x,y+3,x+8,y+13,h.frame,1.5f);
 rect(x+1,y+4,x+7,y+12,h.card,1);
 rect(x+2,y+7,x+6,y+11,lit?h.fill:Shade(h.frame,.6f),1);
 if(diamond)for(int i=0;i<6;++i){
  const float half=3.f-std::abs(i+.5f-3.f);
  rect(x+13.f-half,y+5+i,x+13.f+half,y+6+i,h.frame,0);
 }
}
template<class Rect,class Gradient>
void PaintVanillaFuel(const HudTheme& h,float fraction,Rect rect,Gradient gradient){
 const float a=h.padding,b=h.width-a,y=h.barY,bot=y+h.barHeight;
 for(int i=0;i<h.barHeight;i++){
  const float tip=5.5f-std::abs((i+.5f)*8.f/h.barHeight-4.f);
  const auto c=Shade(h.frame,(i*2<h.barHeight?1.f:.72f));
  rect(a-5-tip,y+i,a-3,y+i+1,c,0);rect(b+3,y+i,b+5+tip,y+i+1,c,0);
 }
 rect(a-1,y-1.5f,b+1,y,h.frame,0);
 rect(a-1,bot,b+1,bot+1.5f,Shade(h.frame,.57f),0);
 rect(a-1,y,a,bot,Shade(h.frame,.72f),0);rect(b,y,b+1,bot,Shade(h.frame,.72f),0);
 const auto c=fraction<.30f?h.warning:h.fill;
 if(fraction>0.f)gradient(a,y,a+(b-a)*std::clamp(fraction,0.f,1.f),bot,Shade(c,1.17f),Shade(c,.86f));
}
struct HudPercentSlot{float x,y,right,bottom,layoutWidth;};
inline HudPercentSlot FuelNumberSlot(int style,const HudTheme& h,bool enabled){
 const float w=static_cast<float>(h.width);
 float edge=w-4.f;
 if(style==VanillaHud)edge=w-h.padding+10.5f;
 if(style==CustomHud)edge=w-std::max(h.padding,h.border+1);
 const float x=edge+6.f;
 const float y=h.barY+(h.barHeight-14.f)*.5f;
 const float end=x+42.f;
 return {x,y,end,y+14.f,enabled?std::max(w,end+2.f):w};
}
inline HudTheme ReserveCustomHudHeader(HudTheme h){
 const int extra=std::max(0,21-h.barY);h.barY+=extra;h.height+=extra;
 return h;
}
}
