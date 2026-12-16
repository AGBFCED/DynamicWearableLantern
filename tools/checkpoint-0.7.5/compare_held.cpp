#include "NifFile.hpp"
#include <cassert>
#include <iostream>
#include <filesystem>
using namespace nifly;namespace fs=std::filesystem;
int main(){
 int files=0,unchanged=0,clearance=0;
 for(auto& entry: fs::recursive_directory_iterator("overlay/meshes/DWL/Held")){
 if(entry.path().extension()!=".nif")continue;
 NifFile got(entry.path()),base(fs::path("../d623-release/held-overlay")/fs::relative(entry.path(),"overlay"));
 assert(got.IsValid()&&base.IsValid());
 auto* grip=got.FindBlockByName<NiShape>("DWL_Held_ForgedGrip");assert(grip);
 auto* prior=base.FindBlockByName<NiShape>("DWL_Held_ForgedGrip");assert(prior);
 std::vector<Vector3> g,old;
 assert(got.GetVertsForShape(grip,g)&&base.GetVertsForShape(prior,old)&&g.size()!=old.size());
 const Vector3 contact{4.f,3.4f,2.f};
 assert(g.size()==64*10*4);
 Vector3 center{};for(size_t k=0;k<10;++k){const auto i=16*40+4*k;center+=g[i]+g[i+1];}
 assert((center/20.f).DistanceTo(contact)<.002f);
 const auto shapes=base.GetShapes();assert(shapes.size()==got.GetShapes().size());
 for(auto* a:shapes){
  if(a==prior)continue;
  auto* b=got.FindBlockByName<NiShape>(a->name.get());assert(b);
  std::vector<Vector3> x,y;assert(base.GetVertsForShape(a,x)&&got.GetVertsForShape(b,y)&&x==y);
  if(a->name.get().find("EmbeddedFlame")!=std::string::npos||
      a->name.get().find("Keyring")!=std::string::npos||a->name.get().find("HingedEye")!=std::string::npos)continue;
  float maxY=-999.f,ringBase=999.f;
  for(auto v:y)maxY=std::max(maxY,v.y);
  for(auto v:g)ringBase=std::min(ringBase,v.y);
  assert(ringBase-maxY>2.f);++clearance;
 }
 ++files;
 }
 assert(files==14&&clearance>0);
 std::cout<<"PASS "<<files<<" actual grip crowns verified; housing clearance checks "<<clearance<<"\n";
}
