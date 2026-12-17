#pragma once
#include "HudSkins.h"
#include <atomic>
#include <charconv>
#include <fstream>
#include <string_view>

namespace dwl::customhud {
enum Layer { Background,Frame,FuelBar,LanternOn,LanternOff,Warning,Label,Percent,Count };
inline constexpr std::array<const char*,Warning+1> paths{
 "Data/Interface/DWL/HUD/Background.png","Data/Interface/DWL/HUD/Frame.png",
 "Data/Interface/DWL/HUD/FuelBar.png","Data/Interface/DWL/HUD/Lantern_ON.png",
 "Data/Interface/DWL/HUD/Lantern_OFF.png","Data/Interface/DWL/HUD/Warning.png"
};
inline constexpr char layoutPath[]="Data/Interface/DWL/HUD/HUD.ini";
inline constexpr std::array<std::string_view,Count> sections{
 "Background","Frame","FuelBar","Lantern_ON","Lantern_OFF","Warning","Label","Percent"
};
struct Part {
 int x,y,w,h;
 HudColor tint{255,255,255,255};
 int font=14;
};
struct Layout {
 int width=284,height=60,opacity=255;
 std::array<Part,Count> parts{{
  {0,0,284,60},{0,0,284,60},{61,35,200,8},
  {7,3,48,54},{7,3,48,54},{181,12,17,18},
  {60,13,119,17,{246,231,199,255},15},{202,13,60,17,{255,219,144,255},15}
 }};
};
inline std::string_view Trim(std::string_view t){
 auto a=t.find_first_not_of(" \t\r\n");
 return a==t.npos?std::string_view{}:t.substr(a,t.find_last_not_of(" \t\r\n")-a+1);
}
// Fixed names and bounded integers. An INI cannot supply a path or change game state.
inline Layout Parse(std::string_view text){
 Layout l;
 if(text.starts_with("\xef\xbb\xbf"))text.remove_prefix(3);
 int section=-1;
 while(!text.empty()){
  auto end=text.find('\n');
  auto s=text.substr(0,end);
  text.remove_prefix(end==text.npos?text.size():end+1);
  s=Trim(s.substr(0,s.find_first_of(";#")));
  if(s.empty())continue;
  if(s.front()=='['){
   section=-1;
   if(s.back()!=']')continue;
   auto name=Trim(s.substr(1,s.size()-2));
   if(name=="Canvas")section=Count;
   for(int i=0;i<Count;++i)if(name==sections[i])section=i;
   continue;
  }
  auto eq=s.find('=');
  if(section<0||eq==s.npos)continue;
  const auto key=Trim(s.substr(0,eq)), raw=Trim(s.substr(eq+1));
  if(raw.empty())continue;
  int n=0;
  auto result=std::from_chars(raw.data(),raw.data()+raw.size(),n);
  if(result.ec!=std::errc{}||result.ptr!=raw.data()+raw.size())continue;
  const int channel=std::clamp(n,0,255);
  if(section==Count){
   if(key=="Width")l.width=std::clamp(n,64,2048);
   if(key=="Height")l.height=std::clamp(n,16,1024);
   if(key=="Opacity")l.opacity=channel;
   continue;
  }
  auto& p=l.parts[section];
  if(key=="X")p.x=n;
  if(key=="Y")p.y=n;
  if(key=="Width")p.w=n;
  if(key=="Height")p.h=n;
  if(key=="Red")p.tint.r=channel;
  if(key=="Green")p.tint.g=channel;
  if(key=="Blue")p.tint.b=channel;
  if(key=="Opacity")p.tint.a=channel;
  if(key=="FontSize")p.font=std::clamp(n,6,96);
 }
 for(auto& p:l.parts){
  p.x=std::clamp(p.x,0,l.width-1);p.y=std::clamp(p.y,0,l.height-1);
  p.w=std::clamp(p.w,1,l.width-p.x);p.h=std::clamp(p.h,1,l.height-p.y);
 }
 return l;
}
inline Layout ReadLayout(){
 std::ifstream f(layoutPath,std::ios::binary|std::ios::ate);
 if(!f)return {};
 const auto size=static_cast<std::streamoff>(f.tellg());
 if(size<1||size>65536)return {};
 std::string s(static_cast<std::size_t>(size),'\0');
 if(!f.seekg(0).read(s.data(),size))return {};
 return Parse(s);
}
// Refuse oversize or non-PNG inputs before handing them to the framework decoder.
inline bool CheckPng(const char* path){
 std::ifstream f(path,std::ios::binary|std::ios::ate);
 if(!f||f.tellg()<57||f.tellg()>8*1024*1024)return false;
 unsigned char b[24]{};
 if(!f.seekg(0).read(reinterpret_cast<char*>(b),sizeof b))return false;
 constexpr unsigned char header[]={137,80,78,71,13,10,26,10,0,0,0,13,'I','H','D','R'};
 if(!std::equal(std::begin(header),std::end(header),b))return false;
 for(int i:{16,20}){
  int dim=b[i+2]*256+b[i+3];
  if(b[i]||b[i+1]||dim==0||dim>2048)return false;
 }
 constexpr unsigned char tail[]={0,0,0,0,73,69,78,68,174,66,96,130};
 return f.seekg(-12,std::ios::end).read(reinterpret_cast<char*>(b),12)&&
        std::equal(std::begin(tail),std::end(tail),b);
}
enum class Status { Untried,Ready,MissingAPI,InvalidImage };
// Textures belong to SKSE Menu Framework for the lifetime of this process.
// Only DrawHud accesses the texture handles. Menu callbacks exchange flags.
struct Skin {
 std::array<void*,Warning+1> texture{};
 Layout layout;
 std::atomic<Status> status{Status::Untried};
 std::atomic<int> failed{-1};
 std::atomic_bool reloadLayout{false};
 template<class Check,class Load>
 bool Prepare(bool available,Check check,Load load){
  if(reloadLayout.exchange(false))layout=ReadLayout();
  auto state=status.load();
  if(state!=Status::Untried)return state==Status::Ready;
  if(!available){status=Status::MissingAPI;return false;}
  layout=ReadLayout();
  for(int i=0;i<=Warning;++i){
   if(!check(paths[i])){failed=i;status=Status::InvalidImage;return false;}
  }
  for(int i=0;i<=Warning;++i){
   texture[i]=load(paths[i]);
   if(!texture[i]){failed=i;status=Status::InvalidImage;return false;}
  }
  status=Status::Ready;
  return true;
 }
};
template<class Draw>
inline void Paint(const Layout& l,bool lit,float fraction,Draw draw){
 const float f=std::isfinite(fraction)?std::clamp(fraction,0.f,1.f):0.f;
 const auto emit=[&](Layer which,float u=1.f){
  const auto& p=l.parts[which];
  if(p.tint.a&&u>0.f)draw(which,p,u);
 };
 emit(Background);
 emit(FuelBar,f);
 emit(Frame);
 emit(lit?LanternOn:LanternOff);
 if(f<.30f)emit(Warning);
}
}

