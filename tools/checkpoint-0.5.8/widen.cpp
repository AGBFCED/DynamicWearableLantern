#include "NifFile.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <set>
using namespace nifly;
namespace fs=std::filesystem;
constexpr float horizontal=1.20f, vertical=1.f;
struct Flame {
 BSTriShape *mesh;
 BSDismemberSkinInstance *inst;
 NiSkinData *skin;
 BSEffectShaderPropertyFloatController *ctl;
 NiFloatData *keys;
 MatTransform bind;
 Vector3 center, wick;
 std::vector<Vector3> world, local;
};
Flame inspect(NifFile& n,bool nordic){
 assert(n.IsValid()&&n.IsSSECompatible()&&!n.HasUnknown());
 const auto* name=nordic?"DWL_Nordic_EmbeddedFlame056":"DWL_Iron_EmbeddedFlame056";
 auto &h=n.GetHeader();
 auto* sh=n.FindBlockByName<BSTriShape>(name);assert(sh&&sh->flags&1&&sh->IsSkinned());
 auto* skin=h.GetBlock<BSDismemberSkinInstance>(sh->SkinInstanceRef());
 assert(skin&&skin->boneRefs.GetSize()==1&&!skin->partitions.empty());
 for(const auto& p:skin->partitions)assert(p.partID==55);
 auto* data=h.GetBlock(skin->dataRef);assert(data&&data->numBones==1);
 std::vector<std::string> bones;
 assert(n.GetShapeBoneList(sh,bones)==1&&bones[0]==(nordic?"DWL_Nordic_SMP_Swing":"DWL_SMP_Swing"));
 auto* fx=dynamic_cast<BSEffectShaderProperty*>(n.GetShader(sh));
 assert(fx&&fx->IsSkinned()&&n.GetAlphaProperty(sh)->flags==4109);
 auto* ctl=h.GetBlock<BSEffectShaderPropertyFloatController>(fx->controllerRef);
 assert(ctl&&ctl->flags==0x48&&ctl->typeOfControlledVariable==8&&ctl->targetRef.index==n.GetBlockID(fx)&&ctl->nextControllerRef.IsEmpty()&&ctl->frequency==1.f&&ctl->phase==0.f);
 auto* interp=h.GetBlock<NiFloatInterpolator>(ctl->interpolatorRef);
 assert(interp);
 auto* keys=h.GetBlock(interp->dataRef);assert(keys&&keys->data.GetNumKeys()==9&&keys->data.GetInterpolationType()==CONST_KEY);
 auto bind=data->bones[0].boneTransform;
 auto c=sh->GetBounds().center;
 Flame f{sh,skin,data,ctl,keys,bind,c,bind.ApplyTransform(c),{},{}};
 assert(n.GetVertsForShape(sh,f.world)&&f.world.size()==8);
 for(auto v:f.world)f.local.push_back(bind.ApplyTransform(v));
 std::unordered_map<std::uint16_t,float> w;
 assert(n.GetShapeBoneWeights(sh,0,w)==8);
 for(unsigned i=0;i<8;++i)assert(w.at(i)==1.f);
 return f;
}
float zBottom(const Flame& f){return std::min_element(f.local.begin(),f.local.end(),[](auto& a,auto& b){return a.z<b.z;})->z;}
Vector3 expand(Vector3 v,const Flame& f,float bottom){
 return {f.wick.x+(v.x-f.wick.x)*horizontal,f.wick.y+(v.y-f.wick.y)*horizontal,bottom+(v.z-bottom)*vertical};
}
void adjust(NifFile& n,bool nordic){
 auto f=inspect(n,nordic);
 const auto bottom=zBottom(f);
 auto toModel=f.bind.InverseTransform();
 float radius=0;
 for(size_t i=0;i<f.local.size();++i){
  f.local[i]=expand(f.local[i],f,bottom);
  f.world[i]=toModel.ApplyTransform(f.local[i]);
  radius=std::max(radius,f.world[i].DistanceTo(f.center));
 }
 n.SetVertsForShape(f.mesh,f.world);
 f.mesh->SetBounds(BoundingSphere(f.center,radius+.02f));
 f.skin->bones[0].bounds=BoundingSphere(f.local);
 assert(f.ctl->startTime==0.f&&std::abs(f.ctl->stopTime-8.f/15.f)<1e-6);
}
int main(int argc,char** argv){
 assert(argc==3);
 fs::path base=argv[1],dest=argv[2];
 unsigned count=0;
 for(const auto& file:fs::recursive_directory_iterator(base)){
  auto p=file.path();if(p.extension()!=".nif"||p.filename().string().find("_ON")==std::string::npos)continue;
  bool N=p.parent_path().filename()=="Nordic";
  auto rp=fs::relative(p,base);
  assert(p.filename().string().find("_ON")!=std::string::npos);
  auto to=dest/rp;
  fs::create_directories(to.parent_path());
  NifFile src(p),work(p);
  auto a=inspect(src,N);
  adjust(work,N);
  assert(work.Save(to,NifSaveOptions{false,false})==0);
  NifFile out(to);
  auto b=inspect(out,N);
  assert(a.center==b.center&&a.mesh->flags==b.mesh->flags&&std::abs(zBottom(a)-zBottom(b))<1e-4f);
  std::vector<Vector2> x,y;
  assert(src.GetUvsForShape(a.mesh,x)&&out.GetUvsForShape(b.mesh,y)&&x.size()==y.size());
  for(size_t i=0;i<x.size();++i)assert(x[i]==y[i]);
  assert(src.GetShapes().size()==out.GetShapes().size());
  for(size_t i=0;i<a.local.size();++i)
   assert(expand(a.local[i],a,zBottom(a)).DistanceTo(b.local[i])<1e-4f);
  for(unsigned i=0;i<9;++i){
   auto ka=a.keys->data.GetKey(i),kb=b.keys->data.GetKey(i);
   assert(ka.value==kb.value&&kb.time==ka.time);
  }
  assert(b.ctl->stopTime==a.ctl->stopTime);
  for(auto* other:out.GetShapes())if(other!=b.mesh){
   auto* original=src.FindBlockByName<NiShape>(other->name.get());
   std::vector<Vector3> v,w;
   assert(original&&out.GetVertsForShape(other,v)&&src.GetVertsForShape(original,w)&&v==w);
  }
  std::cout<<rp<<": width +20%, height unchanged, bottom and light anchor locked; loop "<<a.ctl->stopTime<<" -> "<<b.ctl->stopTime<<" s\n";
  ++count;
 }
 assert(count==6);
}
