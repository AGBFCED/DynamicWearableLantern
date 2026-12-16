#pragma once
#include <algorithm>
#include <charconv>
#include <cstdint>
#include <string>
#include <string_view>
namespace dwl {
struct HudColor{int r,g,b,a;};
struct HudTheme {
 int width=190,height=42,scale=100,padding=10,radius=5,border=0;
 int barY=26,barHeight=6,barRadius=2,textY=5;
 bool icon=false,showText=true;
 HudColor card{12,14,18,208},frame{152,126,82,255},track{70,72,76,255},fill{230,182,94,255},warning{225,102,72,255},label{245,237,219,255};
 std::string title="Lantern",on="ON",off="OFF";
};
constexpr bool CrossedLowFuel(std::uint32_t before,std::uint32_t after,std::uint32_t cap){
 return cap!=0&&100ull*before>=30ull*cap&&100ull*after<30ull*cap;
}
inline std::string_view HudTrim(std::string_view v){
 const auto a=v.find_first_not_of(" \t\r");
 if(a==v.npos)return {};
 return v.substr(a,v.find_last_not_of(" \t\r")-a+1);
}
inline HudTheme ParseHudTheme(std::string_view text){
 HudTheme h;bool section=false;
 if(text.starts_with("\xef\xbb\xbf"))text.remove_prefix(3);
 while(!text.empty()){
  const auto e=text.find('\n');const auto line=HudTrim(text.substr(0,e));
  text=e==text.npos?std::string_view{}:text.substr(e+1);
  if(line.empty()||line.front()==';'||line.front()=='#')continue;
  if(line.front()=='['){section=line=="[HUD]";continue;}
  const auto sep=line.find('=');if(!section||sep==line.npos)continue;
  const auto k=HudTrim(line.substr(0,sep)),v=HudTrim(line.substr(sep+1));
  if(v.empty())continue;
  const auto num=[&](int& value,int lo,int hi){
   int n=0;const auto r=std::from_chars(v.data(),v.data()+v.size(),n);
   if(r.ec==std::errc{}&&r.ptr==v.data()+v.size())value=std::clamp(n,lo,hi);
  };
  const auto str=[&](std::string& value){
   if(v.size()<=40&&std::none_of(v.begin(),v.end(),[](unsigned char c){return c<32||c==127;}))value.assign(v);
  };
  const auto clr=[&](HudColor& c){
   if(v.front()!='#'||(v.size()!=7&&v.size()!=9))return;
   unsigned n=0;const auto r=std::from_chars(v.data()+1,v.data()+v.size(),n,16);
   if(r.ec!=std::errc{}||r.ptr!=v.data()+v.size())return;
   if(v.size()==7)n=(n<<8)|255u;
   c={static_cast<int>((n>>24)&255),static_cast<int>((n>>16)&255),static_cast<int>((n>>8)&255),static_cast<int>(n&255)};
  };
  if(k=="Width")num(h.width,110,560);else if(k=="Height")num(h.height,24,170);
  else if(k=="Scale")num(h.scale,50,180);else if(k=="Padding")num(h.padding,2,50);
  else if(k=="Radius")num(h.radius,0,32);else if(k=="Border")num(h.border,0,8);
  else if(k=="BarY")num(h.barY,1,169);else if(k=="BarHeight")num(h.barHeight,1,60);
  else if(k=="BarRadius")num(h.barRadius,0,25);else if(k=="TextY")num(h.textY,1,140);
  else if(k=="Icon"){int b=h.icon;num(b,0,1);h.icon=b!=0;}
  else if(k=="ShowText"){int b=h.showText;num(b,0,1);h.showText=b!=0;}
  else if(k=="Background")clr(h.card);else if(k=="Frame")clr(h.frame);
  else if(k=="Track")clr(h.track);else if(k=="Fill")clr(h.fill);
  else if(k=="WarningFill")clr(h.warning);else if(k=="TextColor")clr(h.label);
  else if(k=="Title")str(h.title);else if(k=="OnLabel")str(h.on);else if(k=="OffLabel")str(h.off);
 }
 h.padding=std::min(h.padding,(h.width-48)/2);
 h.border=std::min(h.border,(h.height-10)/2);
 h.barHeight=std::clamp(h.barHeight,1,h.height-2*h.border-2);
 h.barY=std::clamp(h.barY,h.border+1,h.height-h.border-h.barHeight-1);
 h.textY=std::clamp(h.textY,1,h.height-16);
 return h;
}
}
