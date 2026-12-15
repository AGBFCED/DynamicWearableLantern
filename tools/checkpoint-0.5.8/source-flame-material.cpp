#include "NifFile.hpp"
#include "Particles.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <iomanip>
#include <unordered_map>
using namespace nifly; namespace fs=std::filesystem;
constexpr auto iron="DWL_Iron_EmbeddedFlame056";
constexpr auto nordic="DWL_Nordic_EmbeddedFlame056";
constexpr float rate=24.f; // 8 source frames across the original average particle life (~1/3 s)
std::string name(bool n){return n?nordic:iron;}
void make(NifFile& n, NifFile& donor, bool N){
 auto& h=n.GetHeader();auto& dh=donor.GetHeader();
 auto* ps=donor.FindBlockByName<NiParticleSystem>("Wisps:0:123");
 assert(ps&&!ps->isWorldSpace);
 auto* source=dh.GetBlock<BSEffectShaderProperty>(ps->shaderPropertyRef.index);
 auto* alpha=dh.GetBlock<NiAlphaProperty>(ps->alphaPropertyRef.index);
 auto* pd=dh.GetBlock(ps->psysDataRef);
 assert(source&&alpha&&pd&&pd->subtexOffsets.size()==8);
 auto* sh=n.FindBlockByName<BSTriShape>(name(N));
 auto* shader=dynamic_cast<BSLightingShaderProperty*>(n.GetShader(sh));
 auto* oldAlpha=n.GetAlphaProperty(sh);
 assert(sh&&sh->IsSkinned()&&sh->flags&1&&shader&&oldAlpha&&!shader->controllerRef.IsEmpty());
 auto dmk=sh->GetBounds().center;
 auto* skin=h.GetBlock<BSDismemberSkinInstance>(sh->SkinInstanceRef());
 auto* data=h.GetBlock(skin->dataRef);
 assert(skin&&data&&skin->boneRefs.GetSize()==1&&data->numBones==1);
 auto& bind=data->bones[0].boneTransform;
 auto toModel=bind.InverseTransform();
 const auto wick=bind.ApplyTransform(dmk);
 float hx=N?1.4f:1.55f;
 float zmin=N?-1.28f:-1.43f,zmax=N?2.3f:2.55f;
 std::vector<Vector3> vertices,norms;
 std::vector<Vector2> uv;
 std::vector<Triangle> tris;
 const std::array<Vector3,2> dirs={Vector3(1,0,0),Vector3(0,1,0)};
 const auto base=pd->subtexOffsets[3];
 assert(base.x==0&&base.y==1&&base.z==.375f&&base.w==.125f);
 constexpr float uPad=.008f,vPad=.0015f;
 for(auto axis:dirs){
  auto i=uint16_t(vertices.size());
  for(auto [x,z]:std::array<std::pair<float,float>,4>{{{-hx,zmin},{hx,zmin},{hx,zmax},{-hx,zmax}}})
   vertices.push_back(toModel.ApplyTransform(wick+axis*x+Vector3(0,0,z)));
  for(int j=0;j<4;++j)norms.push_back(toModel.rotation*Vector3(axis.y,-axis.x,0));
  const auto lo=base.z+vPad,hi=base.z+base.w-vPad;
  uv.emplace_back(uPad,hi);uv.emplace_back(1-uPad,hi);uv.emplace_back(1-uPad,lo);uv.emplace_back(uPad,lo);
  tris.emplace_back(i,i+1,i+2);tris.emplace_back(i,i+2,i+3);
 }
 auto flameColor=Color4(.235294f,.235294f,.235294f,.95f);
 for(auto mod:ps->modifierRefs)if(auto c=dh.GetBlock<BSPSysSimpleColorModifier>(mod.index)) flameColor=c->color2;
 auto id=n.GetBlockID(shader), aid=n.GetBlockID(oldAlpha);
 auto fx=std::make_unique<BSEffectShaderProperty>(*source);
 const auto refTex=fx->sourceTexture.get(), grad=fx->greyscaleTexture.get();
 assert(refTex=="textures\\effects\\FXFireAtlas04.dds"&&grad=="textures\\effects\\gradients\\GradFireExplosion.dds");
 fx->controllerRef.Clear(); fx->SetSkinned(true);
 fx->shaderFlags1&=~SLSF1_SOFT_EFFECT; 
 fx->shaderFlags1|=SLSF1_SKINNED|SLSF1_VERTEX_ALPHA|SLSF1_ZBUFFER_TEST;
 fx->shaderFlags2|=SLSF2_DOUBLE_SIDED|SLSF2_VERTEX_COLORS;
 fx->shaderFlags2&=~SLSF2_ZBUFFER_WRITE;
 fx->uvOffset=Vector2(0,0);fx->uvScale=Vector2(1,1);
 fx->softFalloffDepth=0;
 fx->textureClampMode=CLAMP_S_CLAMP_T;
 auto blend=std::make_unique<NiAlphaProperty>(*alpha);blend->controllerRef.Clear();
 assert(h.ReplaceBlock(id,std::move(fx))==id&&h.ReplaceBlock(aid,std::move(blend))==aid);
 auto dd=std::make_unique<NiFloatData>();
 dd->data.SetInterpolationType(CONST_KEY);
 for(unsigned i=0;i<=pd->subtexOffsets.size();++i){
  auto row=(i+3)%pd->subtexOffsets.size();
  auto k=NiAnimationKey<float>{};k.time=i/rate;k.value=pd->subtexOffsets[row].z-base.z;
  dd->data.AddKey(k);
 }
 auto interp=std::make_unique<NiFloatInterpolator>();
 interp->floatValue=0;interp->dataRef.index=h.AddBlock(std::move(dd));
 auto ctl=std::make_unique<BSEffectShaderPropertyFloatController>();
 ctl->typeOfControlledVariable=8; // V offset, same controlled-variable value in source mLoop
 ctl->interpolatorRef.index=h.AddBlock(std::move(interp));ctl->flags=0x48;
 ctl->targetRef.index=id;ctl->startTime=0;ctl->stopTime=pd->subtexOffsets.size()/rate;
 ctl->frequency=1.f;ctl->phase=0;
 h.GetBlock<BSEffectShaderProperty>(id)->controllerRef.index=h.AddBlock(std::move(ctl));
 auto flags=sh->flags;
 sh->Create(h.GetVersion(),&vertices,&tris,&uv,&norms);
 sh->SetSkinned(true);sh->flags=flags;
 n.SetColorsForShape(sh,std::vector<Color4>(vertices.size(),flameColor));
 n.SetDefaultPartition(sh);
 std::vector<Vector3> local;float r=0;std::vector<uint8_t> bi{0};std::vector<float> wi{1.f};
 data->bones[0].vertexWeights.clear();
 for(uint16_t i=0;i<vertices.size();++i){
  n.SetShapeVertWeights(name(N),i,bi,wi);data->bones[0].vertexWeights.emplace_back(i,1.f);
  local.push_back(bind.ApplyTransform(vertices[i]));r=std::max(r,dmk.DistanceTo(vertices[i]));
 }
 data->hasVertWeights=1;data->bones[0].numVertices=vertices.size();
 data->bones[0].bounds=BoundingSphere(local);sh->SetBounds(BoundingSphere(dmk,r+.02f));
 n.UpdateSkinPartitions(sh);
 for(auto& a:skin->partitions){a.partID=55;a.flags=PartitionFlags(PF_EDITOR_VISIBLE|PF_START_NET_BONESET);}
 n.CalcTangentsForShape(sh);
 n.DeleteUnreferencedBlocks<NiObject>();
}
void verify(NifFile& n,NifFile& old,bool N){
 auto sh=n.FindBlockByName<BSTriShape>(name(N)), prev=old.FindBlockByName<BSTriShape>(name(N));
 assert(sh&&prev&&sh->flags==prev->flags&&(sh->flags&1)&&sh->GetBounds().center==prev->GetBounds().center);
 assert(n.GetShapes().size()==old.GetShapes().size()&&sh->GetNumVertices()==8);
 auto& h=n.GetHeader();
 auto* fx=dynamic_cast<BSEffectShaderProperty*>(n.GetShader(sh));
 assert(fx&&fx->sourceTexture.get()=="textures\\effects\\FXFireAtlas04.dds"&&fx->greyscaleTexture.get()=="textures\\effects\\gradients\\GradFireExplosion.dds");
 assert((fx->shaderFlags1&SLSF1_SKINNED)&&!(fx->shaderFlags1&SLSF1_SOFT_EFFECT)&&n.GetAlphaProperty(sh)->flags==4109);
 auto* ctr=h.GetBlock<BSEffectShaderPropertyFloatController>(fx->controllerRef);
 assert(ctr&&ctr->typeOfControlledVariable==8&&ctr->flags==0x48&&ctr->targetRef.index==n.GetBlockID(fx)&&ctr->nextControllerRef.IsEmpty());
 auto* it=h.GetBlock<NiFloatInterpolator>(ctr->interpolatorRef.index);
 auto* keys=h.GetBlock(it->dataRef);assert(keys->data.GetNumKeys()==9);
 const auto instance=h.GetBlock<BSDismemberSkinInstance>(sh->SkinInstanceRef());
 assert(instance&&instance->boneRefs.GetSize()==1);
 for(auto p:instance->partitions)assert(p.partID==55);
 std::vector<std::string> bones;assert(n.GetShapeBoneList(sh,bones)==1&&bones[0]==(N?"DWL_Nordic_SMP_Swing":"DWL_SMP_Swing"));
 MatTransform b,bi;assert(n.GetNodeTransformToGlobal(bones[0],b)&&n.GetShapeTransformSkinToBone(sh,0,bi));
 std::vector<Vector3> v;assert(n.GetVertsForShape(sh,v));
 std::unordered_map<uint16_t,float> w;assert(n.GetShapeBoneWeights(sh,0,w)==v.size());
 for(unsigned i=0;i<v.size();++i)assert(w.at(i)==1.f&&v[i].DistanceTo(b.ApplyTransform(bi.ApplyTransform(v[i])))<1e-4f);
 for(auto x:n.GetShapes())if(x!=sh){
  auto y=old.FindBlockByName<NiShape>(x->name.get());assert(y&&x->flags==y->flags);
  std::vector<Vector3> zv,zy;assert(n.GetVertsForShape(x,zv)&&old.GetVertsForShape(y,zy)&&zv==zy);
  for(unsigned i=0;i<9;++i){
   std::string t,u;n.GetTextureSlot(x,t,i);old.GetTextureSlot(y,u,i);assert(t==u);
  }
 }
 auto c=sh->GetBounds().center;auto l=bi.ApplyTransform(c);
 std::cout<<std::setprecision(7)<<" center ("<<c.x<<","<<c.y<<","<<c.z<<") local ("<<l.x<<","<<l.y<<","<<l.z<<")\n";
}
int main(int ac,char** av){
 assert(ac==4);fs::path src=av[1],dst=av[2];NifFile donor{fs::path(av[3])};assert(donor.IsValid()&&!donor.HasUnknown());
 for(const auto& file:fs::recursive_directory_iterator(src/"meshes/DWL")){
  auto path=file.path();auto base=path.filename().string();bool N=path.parent_path().filename()=="Nordic";
  if(!file.is_regular_file()||path.extension()!=".nif"||(base.find("_ON")==std::string::npos))continue;
  auto out=dst/fs::relative(path,src);fs::create_directories(out.parent_path());
  NifFile n(path),old(path);assert(n.IsValid()&&n.IsSSECompatible()&&!n.HasUnknown());
  make(n,donor,N);
  assert(n.Save(out,NifSaveOptions{false,false})==0);
  NifFile reopened(out);assert(reopened.IsValid()&&reopened.IsSSECompatible()&&!reopened.HasUnknown());
  std::cout<<fs::relative(path,src).string();verify(reopened,old,N);
 }
}
