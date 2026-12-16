#include "NifFile.hpp"
#include <filesystem>
#include <iostream>
#include <cmath>
using namespace nifly;
namespace fs=std::filesystem;
int main(int argc,char** argv){
 int files=0,normal=0,cutout=0,translucent=0,unsure=0;
 for(auto& file:fs::recursive_directory_iterator(argv[1])){
  if(file.path().extension()!=".nif")continue;
  NifFile f{file.path()};if(!f.IsValid())return 2;
  ++files;
  for(auto* shape:f.GetShapes()){
   const auto name=shape->name.get();
   if(name=="DWL_Held_EmbeddedFlame")continue;
   ++normal;
   auto* a=f.GetAlphaProperty(shape);
   auto* s=f.GetShader(shape);
   if(a){if(a->flags&1)++translucent;else ++cutout;}
   if(!s||s->GetAlpha()<.9999f||(s&&s->HasVertexAlpha())){
    ++unsure;std::cout << file.path() <<": "<<name<<" material alpha="<<(s?s->GetAlpha():-1)<<" vertexAlpha="<<(s&&s->HasVertexAlpha())<<"\n";
   }
  }
 }
 std::cout<<"files="<<files<<" nonflame_shapes="<<normal<<" alpha_blend="<<translucent<<" alpha_test_only="<<cutout<<" shader_or_vertex_alpha="<<unsure<<"\n";
 return files==14?0:3;
}
