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
  h.card={8,4,5,249};h.frame={44,35,28,255};
  h.track={38,38,38,0};h.fill={225,175,61,255};h.warning=h.fill;h.label={222,222,222,255};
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
struct NordicMeter{
 std::array<MeterPoint,6> frame{},interior{};
 std::array<MeterPoint,8> fuel{};
 int count{};
 float clipX{};
};
inline NordicMeter BuildNordicMeter(const HudTheme& h,float fraction){
 const float left=4.f,right=h.width-4.f,top=h.barY-2.f,bottom=h.barY+h.barHeight+2.f;
 const float mid=(top+bottom)*.5f,half=(bottom-top)*.5f;
 const float tip=std::min((right-left)*.24f,half*1.25f),slope=tip/half;
 const float gap=std::min(1.25f,half*.45f),offset=gap*std::sqrt(1.f+slope*slope),insetTip=(half-gap)*slope;
 NordicMeter out;
 out.frame={MeterPoint{left,mid},{left+tip,top},{right-tip,top},{right,mid},{right-tip,bottom},{left+tip,bottom}};
 out.interior={MeterPoint{left+offset,mid},{left+offset+insetTip,top+gap},{right-offset-insetTip,top+gap},
    {right-offset,mid},{right-offset-insetTip,bottom-gap},{left+offset+insetTip,bottom-gap}};
 const float f=std::isfinite(fraction)?std::clamp(fraction,0.f,1.f):0.f;
 out.clipX=left+offset+(right-left-2.f*offset)*f;
 if(f<=0.f)return out;
 if(f>=1.f){std::copy(out.interior.begin(),out.interior.end(),out.fuel.begin());out.count=6;return out;}
 auto a=out.interior.back();
 const auto sameMeterVertex=[](MeterPoint p,MeterPoint q){return std::abs(p.x-q.x)<.00001f&&std::abs(p.y-q.y)<.00001f;};
 const auto add=[&](MeterPoint q){if(!out.count||!sameMeterVertex(out.fuel[out.count-1],q))out.fuel[out.count++]=q;};
 for(auto b:out.interior){
  const bool ia=a.x<=out.clipX,ib=b.x<=out.clipX;
  if(ia!=ib)add({out.clipX,a.y+(b.y-a.y)*(out.clipX-a.x)/(b.x-a.x)});
  if(ib)add(b);
  a=b;
 }
 if(out.count>1&&sameMeterVertex(out.fuel.front(),out.fuel[out.count-1]))--out.count;
 return out;
}
template<class Rect>
void PaintNordicScan(const NordicMeter& q,HudColor frame,HudColor fill,float step,Rect rect){
 const auto& a=q.frame;const auto& b=q.interior;
 const auto x=[](const auto& p,float y){
  const float k=std::min(1.f,std::abs(y-p[0].y)/(p[0].y-p[1].y));
  return std::array{p[0].x+(p[1].x-p[0].x)*k,p[3].x+(p[2].x-p[3].x)*k};
 };
 for(float y=a[1].y;y<a[4].y;y+=step){
  const float z=std::min(a[4].y,y+step),m=(y+z)*.5f;
  const auto o=x(a,m);
  if(m<b[1].y||m>b[4].y){rect(o[0],y,o[1],z,frame,0);continue;}
  const auto i=x(b,m);rect(o[0],y,i[0],z,frame,0);rect(i[1],y,o[1],z,frame,0);
  const float right=std::min(i[1],q.clipX);
  if(q.count>=3&&right>i[0])rect(i[0],y,right,z,Shade(fill,1.15f-.31f*(m-b[1].y)/(b[4].y-b[1].y)),0);
 }
}
// Presets draw their own texture-free bar + icon. Rect spans are consumed by
// the existing SKSE Menu Framework renderer and can also be tested offline.
template<class Rect>
void PaintPresetFuel(int style,const HudTheme& h,float fraction,bool lit,Rect rect){
 if(style!=VanillaHud)return;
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
 // Original oil-flask glyph, warm when lit; separate from the base HUD assets.
 rect(13,2,17,5,h.frame,0);
 rect(11,5,19,15,h.frame,2.f);
 rect(12,6,18,14,h.card,1);
 rect(13,9,17,13,lit?fill:h.track,1);
}
}
