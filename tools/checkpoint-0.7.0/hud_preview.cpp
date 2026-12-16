#include "HudSkins.h"
#include <iostream>
int main(){
 for(int s:{dwl::VanillaHud,dwl::NordicHud}){
  auto h=dwl::HudThemeFor(s,dwl::HudTheme{});
  std::cout<<s<<' '<<h.width<<' '<<h.height<<'\n';
  dwl::PaintPresetFuel(s,h,.64f,true,[](float x,float y,float q,float z,dwl::HudColor c,float rad){
   std::cout<<x<<' '<<y<<' '<<q<<' '<<z<<' '<<c.r<<' '<<c.g<<' '<<c.b<<' '<<c.a<<' '<<rad<<'\n';
  });
  std::cout<<"END\n";
 }
}
