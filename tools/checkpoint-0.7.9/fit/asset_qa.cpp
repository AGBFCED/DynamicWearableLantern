#include "NifFile.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <filesystem>
#include <cmath>
using namespace nifly;namespace fs=std::filesystem;
std::vector<Vector3> verts(NifFile& f,NiShape* s){std::vector<Vector3> a;assert(f.GetVertsForShape(s,a));return a;}
int main(){
 int files=0,shapes=0;
 for(auto& entry:fs::recursive_directory_iterator("overlay/meshes/DWL/Held")){
  if(entry.path().extension()!=".nif")continue;
  NifFile pre(fs::path("../d627-release/overlay")/fs::relative(entry.path(),"overlay")),n(entry.path());
  assert(pre.IsValid()&&n.IsValid());assert(pre.GetShapes().size()==n.GetShapes().size());
  const Vector3 drop{0,-1.35f,0},crown{4,3.4f,2};
  for(auto* a:pre.GetShapes()){
   auto* b=n.FindBlockByName<NiShape>(a->name.get());assert(b&&a->flags==b->flags);
   auto p=verts(pre,a),q=verts(n,b);assert(p.size()==q.size());
   if(a->name.get()=="DWL_Held_ForgedGrip"){
    Vector3 center{};for(size_t k=0;k<10;++k){const auto i=16*40+4*k;center+=q[i]+q[i+1];}
    assert((center/20.f).DistanceTo(crown)<.002f);
   }else{
    for(size_t i=0;i<p.size();++i)assert((p[i]+drop).DistanceTo(q[i])<.001f);
    ++shapes;
   }
   auto* x=pre.GetShader(a),*y=n.GetShader(b);assert((x==nullptr)==(y==nullptr));
   if(auto* first=dynamic_cast<BSLightingShaderProperty*>(x)){
    auto* sec=dynamic_cast<BSLightingShaderProperty*>(y);assert(sec&&first->shaderFlags1==sec->shaderFlags1&&first->shaderFlags2==sec->shaderFlags2);
   }
  }
  ++files;
 }
 assert(files==14);
 std::cout<<"PASS same grip crown on 14 hand meshes; "<<shapes<<" housing/flame/hinge shapes exactly 1.35 lower than 0.7.7\n";
}
