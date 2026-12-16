#include "NifFile.hpp"
#include <cassert>
#include <iostream>
#include <filesystem>
#include <algorithm>
using namespace nifly;namespace fs=std::filesystem;
int main(){
 int checked=0;
 for(auto& f:fs::recursive_directory_iterator("overlay")){
  if(f.path().filename()!="Display_Swing.nif")continue;
  NifFile n(f.path());assert(n.IsValid());Vector3 lo{999,999,999},hi{-999,-999,-999};
  auto* flame=n.FindBlockByName<NiShape>("DWL_RenderEmbeddedFlame");assert(flame);
  for(auto* s:n.GetShapes()){
   if(s==flame)continue;
   std::vector<Vector3> v;assert(n.GetVertsForShape(s,v));
   for(const auto& p:v){
    lo.x=std::min(lo.x,p.x);lo.y=std::min(lo.y,p.y);lo.z=std::min(lo.z,p.z);
    hi.x=std::max(hi.x,p.x);hi.y=std::max(hi.y,p.y);hi.z=std::max(hi.z,p.z);
   }
  }
  const auto p=flame->GetBounds().center;
  assert(p.x>lo.x&&p.x<hi.x&&p.y>lo.y&&p.y<hi.y&&p.z>lo.z&&p.z<hi.z);
  std::cout<<f.path().parent_path().filename()<<" center relative to shell: "
    <<(p.x-lo.x)/(hi.x-lo.x)<<","<<(p.y-lo.y)/(hi.y-lo.y)<<","<<(p.z-lo.z)/(hi.z-lo.z)<<"\n";
  ++checked;
 }
 assert(checked==7);
 std::cout<<"PASS all seven original flame centers within their swinging housing bounds\n";
}
