#include "CustomHud.h"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <limits>
#include <vector>
using namespace dwl;
using namespace dwl::customhud;
namespace fs=std::filesystem;
int main(){
 Settings cfg;
 for(int style=0;style<=2;style++){cfg.hudStyle=style;assert(Normalize(cfg).hudStyle==style);}
 cfg.hudStyle=3;assert(Normalize(cfg).hudStyle==VanillaHud);
 auto l=Parse("\xef\xbb\xbf[Canvas]\r\nWidth=352 ; width\nHeight=80\nOpacity=174\n[FuelBar]\nX=29\nWidth=319\n[Percent]\nRed=25\nFontSize=17\n");
 assert(l.width==352&&l.height==80&&l.opacity==174&&l.parts[FuelBar].x==29&&l.parts[FuelBar].w==319);
 assert(l.parts[Percent].tint.r==25&&l.parts[Percent].font==17);
 auto bad=Parse("[Canvas]\nWidth=9999999999999999\nHeight=-100\n[Frame]\nX=-58\nY=2147483647\nWidth=5000\nOpacity=256\n[Label]\nRed=12z\nBlue=-4\nFontSize=9000\n");
 assert(bad.width==284&&bad.height==16&&bad.parts[Frame].y==15&&bad.parts[Frame].x==0);
 assert(bad.parts[Frame].w==284&&bad.parts[Frame].h==1&&bad.parts[Frame].tint.a==255);
 assert(bad.parts[Label].tint.r==246&&bad.parts[Label].tint.b==0&&bad.parts[Label].font==96);
 for(bool on:{false,true})for(int v=-1;v<=101;++v){
  const float f=v/100.f;
  std::vector<Layer> order;
  Paint(l,on,f,[&](Layer i,const Part& p,float u){
   assert(&p==&l.parts[i]);
   if(i==FuelBar)assert(u==std::clamp(f,0.f,1.f));else assert(u==1.f);
   order.push_back(i);
  });
  std::vector<Layer> expected{Background};
  if(v>0)expected.push_back(FuelBar);
  expected.push_back(Frame);expected.push_back(on?LanternOn:LanternOff);
  if(v<30)expected.push_back(Warning);
  assert(order==expected);
 }
 l.parts[Warning].tint.a=0;
 Paint(l,true,std::numeric_limits<float>::quiet_NaN(),[](Layer i,const Part&,float){assert(i!=Warning&&i!=FuelBar);});
 int loaded=0;
 auto mock=[&](const char*)->void*{++loaded;return &loaded;};
 Skin unavailable;
 assert(!unavailable.Prepare(false,CheckPng,mock)&&unavailable.status==Status::MissingAPI);
 for(int i=0;i<=Warning;++i){
  Skin fail;int count=0;
  assert(!fail.Prepare(true,[&](const char*){return count++!=i;},mock));
  assert(fail.status==Status::InvalidImage&&fail.failed==i&&loaded==0);
  assert(!fail.Prepare(true,CheckPng,mock)&&loaded==0);
  Skin decode;int pass=0;
  assert(!decode.Prepare(true,[](const char*){return true;},[&](const char*)->void*{return pass++==i?nullptr:&pass;}));
  assert(decode.failed==i);
 }
 const auto cwd=fs::current_path();
 for(auto skin:{"Amber","Moon"}){
  const auto folder=cwd/"build-tests"/skin;
  fs::create_directories(folder/"Data");
  for(auto file:customhud::paths){
   const auto target=folder/file;
   fs::create_directories(target.parent_path());
   fs::copy_file(cwd/skin/fs::path(file).lexically_relative("Data"),target,fs::copy_options::overwrite_existing);
  }
  fs::current_path(folder);
  fs::copy_file(cwd/skin/"Interface/DWL/HUD/HUD.ini",layoutPath,fs::copy_options::overwrite_existing);
  Skin active;
  loaded=0;
  for(int i=0;i<5000;++i)assert(active.Prepare(true,CheckPng,mock));
  assert(loaded==6&&active.status==Status::Ready);
  assert(active.layout.parts[Percent].tint.r==(std::string_view(skin)=="Moon"?159:255));
  std::ofstream(layoutPath)<<"[Label]\nFontSize=22\n";
  active.reloadLayout=true;assert(active.Prepare(true,CheckPng,mock));
  assert(loaded==6&&active.layout.parts[Label].font==22);
  std::ofstream(customhud::paths[LanternOff])<<"bad image";
  assert(!CheckPng(customhud::paths[LanternOff]));
  assert(!CheckPng("missing.png"));
  fs::current_path(cwd);
 }
 std::cout<<"PASS two HUD skins, 206 fuel/state combinations, defaults, malformed INI, missing images, failed decode, 10000 cache checks and live INI reload\n";
}
