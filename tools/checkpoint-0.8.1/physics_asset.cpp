#include "NifFile.hpp"
#include "Animation.hpp"
#include <cassert>
#include <array>
#include <filesystem>
#include <iostream>
#include <vector>
using namespace nifly;namespace fs=std::filesystem;
int main(int ac,char** av){
 assert(ac==3);
 const fs::path in=av[1],out=av[2];NifFile n(in),src(in);
 assert(n.IsValid()&&n.IsSSECompatible()&&!n.HasUnknown());
 auto* root=n.GetRootNode();
 assert(root&&root->transform.translation==Vector3());
 root->extraDataRefs.Clear();
 auto* ring=n.FindBlockByName<NiShape>("DWL_Held_ForgedGrip");assert(ring);n.DeleteShape(ring);
 auto* flame=n.FindBlockByName<NiShape>("DWL_Held_EmbeddedFlame");assert(flame);
 flame->name.get()="DWL_RenderEmbeddedFlame";flame->flags|=1u;
 n.DeleteUnreferencedBlocks();fs::create_directories(out.parent_path());assert(n.Save(out,NifSaveOptions{false,false})==0);
 NifFile r(out);assert(r.IsValid()&&r.IsSSECompatible()&&!r.HasUnknown()&&r.GetRootNode()->extraDataRefs.GetSize()==0);
 assert(!r.FindBlockByName<NiStringExtraData>("HDT Skinned Mesh Physics Object")&&!r.FindBlockByName<NiStringExtraData>("Prn"));
 assert(r.GetShapes().size()+1==src.GetShapes().size());
 unsigned fires=0;
 for(auto* s:r.GetShapes()){
  bool fire=s->name.get()=="DWL_RenderEmbeddedFlame";if(fire)++fires;
  auto* p=src.FindBlockByName<NiShape>(fire?"DWL_Held_EmbeddedFlame":s->name.get());assert(p&&s->flags==p->flags);
  const auto* a=static_cast<BSTriShape*>(s),*b=static_cast<BSTriShape*>(p);
  std::vector<std::string> bones;assert(r.GetShapeBoneList(s,bones)==1&&bones.size()==1&&bones[0]=="DWL_Held_SMP_Swing");
  MatTransform m,v;
  assert(r.GetShapeTransformSkinToBone(s,0,m)&&src.GetShapeTransformSkinToBone(p,0,v)&&m.translation==v.translation&&m.rotation==v.rotation&&m.scale==v.scale);
  assert(r.GetShapeTransformGlobalToSkin(s,m)&&src.GetShapeTransformGlobalToSkin(p,v)&&m.translation==v.translation&&m.rotation==v.rotation&&m.scale==v.scale);
  auto* inst=r.GetHeader().GetBlock<BSDismemberSkinInstance>(s->SkinInstanceRef());
  assert(inst&&inst->targetRef.index==r.GetBlockID(r.GetRootNode())&&inst->partitions.size()==1&&inst->partitions[0].partID==39);
  std::vector<Vector3> x,y;assert(r.GetVertsForShape(s,x)&&src.GetVertsForShape(p,y)&&x==y);
  assert(s->GetBounds().center==p->GetBounds().center&&s->GetBounds().radius==p->GetBounds().radius);
  assert(a->vertData.size()==b->vertData.size());
  for(size_t i=0;i<a->vertData.size();++i)for(unsigned lane=0;lane<4;++lane){
   assert(a->vertData[i].weights[lane]==b->vertData[i].weights[lane]);
   assert(a->vertData[i].weightBones[lane]==b->vertData[i].weightBones[lane]);
  }
  std::unordered_map<uint16_t,float> w1,w2;
  assert(r.GetShapeBoneWeights(s,0,w1)==src.GetShapeBoneWeights(p,0,w2)&&w1==w2);
  std::vector<Triangle> tx,ty;assert(s->GetTriangles(tx)&&p->GetTriangles(ty)&&tx==ty);
  std::vector<Vector2> u1,u2;assert(r.GetUvsForShape(s,u1)&&src.GetUvsForShape(p,u2)&&u1.size()==u2.size());
  for(size_t i=0;i<u1.size();++i)assert(u1[i].u==u2[i].u&&u1[i].v==u2[i].v);
  for(unsigned i=0;i<9;++i){std::string tt,oo;r.GetTextureSlot(s,tt,i);src.GetTextureSlot(p,oo,i);assert(tt==oo);}
  auto* q=r.GetShader(s),*o=src.GetShader(p);assert(q&&o&&q->controllerRef.IsEmpty()==o->controllerRef.IsEmpty());
  if(!q->controllerRef.IsEmpty()){
   auto* c=r.GetHeader().GetBlock<BSEffectShaderPropertyFloatController>(q->controllerRef);
   auto* d=src.GetHeader().GetBlock<BSEffectShaderPropertyFloatController>(o->controllerRef);
   assert(c&&d&&c->typeOfControlledVariable==d->typeOfControlledVariable&&c->flags==d->flags&&c->frequency==d->frequency);
   assert(c->targetRef.index==r.GetBlockID(q)&&d->targetRef.index==src.GetBlockID(o));
  }
 }
 assert(fires==1);
 std::cout<<"PASS original HDT swing bind, skin buffers, textures and flame preserved: "<<r.GetShapes().size()<<" shapes "<<out<<"\n";
}
