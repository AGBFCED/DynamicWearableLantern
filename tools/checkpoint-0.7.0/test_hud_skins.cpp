#include "HudSkins.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>
using namespace dwl;
struct Span { float x,y,r,b,rad;HudColor color; };
int main(){
 HudTheme custom;custom.width=317;custom.scale=125;custom.title="Oil";custom.fill={200,20,25,255};
 assert(Normalize(Settings{}).hudStyle==VanillaHud);
 Settings corrupt;corrupt.hudStyle=97;assert(Normalize(corrupt).hudStyle==VanillaHud);
 assert(HudThemeFor(CustomHud,custom).width==317&&HudThemeFor(CustomHud,custom).fill.r==200);
 const auto applied=HudThemeFor(VanillaHud,custom);
 assert(applied.scale==125&&applied.title=="Oil");
 for(int style:{VanillaHud,NordicHud}){
  const auto h=HudThemeFor(style,custom);
  std::vector<int> counts;
  for(float fraction:{0.f,.29f,.30f,.5f,1.f}){
   std::vector<Span> v;
   PaintPresetFuel(style,h,fraction,true,[&](float x,float y,float r,float b,HudColor c,float rad){v.push_back({x,y,r,b,rad,c});});
   assert(v.size()<65);
   int n=0;
   // Last four elements are the separate icon; gauge runs are immediately before it.
   for(auto a:v){
    assert(a.x>=0&&a.y>=0&&a.r>a.x&&a.b>a.y&&a.r<=h.width&&a.b<=h.height);
    if(a.x==h.padding&&a.y>=h.barY&&a.b<=h.barY+h.barHeight&&a.b-a.y==1.f){
     const float length=(h.width-h.padding*2)*fraction;
     assert(std::abs(a.r-a.x-length)<.0001f);
     auto raw=fraction<.30f?h.warning:h.fill;
     assert(a.color.r>=raw.r*.75f&&a.color.r<=std::min(255.f,raw.r*1.25f));
     n++;
    }
   }
   assert(n==(fraction==0?0:h.barHeight));
  }
 }
 assert(CrossedLowFuel(30,29,100)&&!CrossedLowFuel(29,28,100));
 std::cout<<"Vanilla/Nordic live draw spans: fuel bounds and warning threshold pass; custom style unchanged; persistable mode accepted\n";
}
