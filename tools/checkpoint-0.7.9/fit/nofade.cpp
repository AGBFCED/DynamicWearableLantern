#include "NifFile.hpp"
#include <cassert>
#include <iostream>
#include <unordered_set>
using namespace nifly;
namespace fs=std::filesystem;
int main(int argc,char** argv){
 assert(argc==3);NifFile f{fs::path(argv[1])};
 assert(f.IsValid()&&f.IsSSECompatible()&&!f.HasUnknown());
 std::unordered_set<BSLightingShaderProperty*> body;
 std::unordered_set<NiShader*> flame;
 for(auto* shape:f.GetShapes()){
  auto* sh=f.GetShader(shape);
  if(shape->name.get().find("EmbeddedFlame")!=std::string::npos){if(sh)flame.insert(sh);continue;}
  if(auto* lighting=dynamic_cast<BSLightingShaderProperty*>(sh))body.insert(lighting);
 }
 assert(!body.empty());for(auto* s:body){
  assert(!flame.contains(s));
  s->shaderFlags2|=SLSF2_NO_FADE;
 }
 const fs::path out=argv[2];fs::create_directories(out.parent_path());
 assert(f.Save(out,NifSaveOptions{false,false})==0);
 NifFile reread(out);assert(reread.IsValid()&&reread.GetShapes().size()==f.GetShapes().size());
 NifFile src{fs::path(argv[1])};
 int changed=0;auto orig=src.GetShapes(),got=reread.GetShapes();
 for(size_t i=0;i<got.size();++i){
  auto* from=orig[i];auto* to=got[i];assert(from->name.get()==to->name.get()&&from->flags==to->flags);
  std::vector<Vector3> a,b;assert(src.GetVertsForShape(from,a)&&reread.GetVertsForShape(to,b)&&a==b);
  assert(from->GetBounds().center==to->GetBounds().center&&from->GetBounds().radius==to->GetBounds().radius);
  auto* x=dynamic_cast<BSLightingShaderProperty*>(src.GetShader(from));auto* y=dynamic_cast<BSLightingShaderProperty*>(reread.GetShader(to));assert(bool(x)==bool(y));
  if(!x)continue;
  assert(x->shaderFlags1==y->shaderFlags1);
  const bool flameShape=from->name.get().find("EmbeddedFlame")!=std::string::npos;
  assert(y->shaderFlags2==(x->shaderFlags2|(flameShape?0u:SLSF2_NO_FADE)));
  if(x->shaderFlags2!=y->shaderFlags2)++changed;
 }
 assert(changed>0);
 std::cout<<"PASS model-only no fade "<<changed<<" shapes: "<<out.filename()<<'\n';
}
