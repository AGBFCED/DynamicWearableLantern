#pragma once
#include <array>
#include <cmath>
#include "HudTheme.h"
#include "State.h"
namespace dwl {
inline HudTheme HudThemeFor(int style){
 HudTheme h;h.width=210;h.height=34;h.padding=20;h.barY=21;
 if(style==NordicHud){
  // Fixed hexagonal bezel with gold contents and transparent empty area.
  h.width=224;h.height=37;h.barY=22;h.barHeight=8;h.padding=24;
  h.card={10,10,10,255};h.frame={49,49,49,255};
  h.track={38,38,38,0};h.fill={205,169,75,255};h.warning=h.fill;h.label={222,222,222,255};
 }else{
  h.barHeight=8;h.card={7,8,9,220};h.frame={151,151,145,237};
  h.track={19,19,20,171};h.fill={179,130,55,249};h.warning={165,86,46,247};h.label={225,224,216,255};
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
template<class Rect,class Cap,class Gradient>
void PaintVanillaFuel(const HudTheme& h,float fraction,Rect rect,Cap cap,Gradient gradient){
 const float a=h.padding,b=h.width-a,y=h.barY,bot=y+h.barHeight,mid=(y+bot)*.5f;
 // Narrow dark well and pale bevel; no game HUD files are overridden.
 rect(a-3.f,y-2.f,b+3.f,bot+2.f,h.card,0);
 cap({a-9.f,mid},{a-3.f,y-2.f},{a-3.f,bot+2.f},h.card);
 cap({b+9.f,mid},{b+3.f,y-2.f},{b+3.f,bot+2.f},h.card);
 cap({a-7.5f,mid},{a-3.f,y-.8f},{a-3.f,bot+.8f},Shade(h.frame,.56f));
 cap({b+7.5f,mid},{b+3.f,y-.8f},{b+3.f,bot+.8f},Shade(h.frame,.56f));
 gradient(a-3.f,y-1.8f,b+3.f,y-.65f,Shade(h.frame,1.13f),Shade(h.frame,.62f));
 gradient(a-3.f,bot+.65f,b+3.f,bot+1.8f,Shade(h.frame,.55f),Shade(h.frame,.89f));
 rect(a,y,b,bot,h.track,0);
 const float f=std::isfinite(fraction)?std::clamp(fraction,0.f,1.f):0.f;
 if(f>0.f){const auto oil=f<.30f?h.warning:h.fill;const float end=a+(b-a)*f;
  gradient(a,y,end,y+h.barHeight*.48f,Shade(oil,1.30f),Shade(oil,.99f));
  gradient(a,y+h.barHeight*.48f,end,bot,Shade(oil,.88f),Shade(oil,.47f));
 }
}
struct HudPercentSlot{float x,y,right,bottom;};
inline HudPercentSlot FuelNumberSlot(int style,const HudTheme& h){
 const float right=(style==NordicHud?h.width-4.f:h.width-h.padding+9.f)-4.f;
 const float bottom=h.barY-4.f;
 return {std::max(0.f,right-44.f),std::max(0.f,bottom-14.f),right,bottom};
}
}
