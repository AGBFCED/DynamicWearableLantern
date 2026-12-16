#include "NifFile.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <unordered_map>
using namespace nifly; namespace fs=std::filesystem;
std::ostream& print(std::ostream& out,Vector3 v){return out<<'('<<v.x<<','<<v.y<<','<<v.z<<')';}
std::vector<Vector3> verts(NifFile& n,NiShape* s){std::vector<Vector3> a;assert(n.GetVertsForShape(s,a)&&!a.empty());return a;}
MatTransform world(NifFile& n,const std::string& s){MatTransform r;assert(n.GetNodeTransformToGlobal(s,r));return r;}
MatTransform inv(NifFile& n,NiShape* s){MatTransform r;assert(n.GetShapeTransformSkinToBone(s,0,r));return r;}
std::string bone(NifFile& n,NiShape* s){std::vector<std::string> a;assert(n.GetShapeBoneList(s,a)==1&&a.size()==1);return a[0];}
Matrix3 rotate(Vector3 k,float a){
 float c=std::cos(a),q=1-c,s=std::sin(a),x=k.x,y=k.y,z=k.z;
 return {c+x*x*q,x*y*q-z*s,x*z*q+y*s,y*x*q+z*s,c+y*y*q,y*z*q-x*s,z*x*q-y*s,z*y*q+x*s,c+z*z*q};
}
void rotateBasis(NifFile& n, NiShape* s, const Matrix3& r){
 std::vector<Vector3> x;
 if(auto nx=n.GetNormalsForShape(s)){x=*nx;for(auto& v:x)v=r*v; n.SetNormalsForShape(s,x);}
 if(n.GetTangentsForShape(s,x)){for(auto& v:x)v=r*v; n.SetTangentsForShape(s,x);}
 if(n.GetBitangentsForShape(s,x)){for(auto& v:x)v=r*v; n.SetBitangentsForShape(s,x);}
}

struct Art {
 std::string material; std::vector<Vector3> p,n; std::vector<Vector2> uv;
 std::vector<Triangle> t; float metal=0,rough=0;
};
#include "keyring.hpp"
void skin(NifFile& f,NiShape* s,const MatTransform& a,bool fixed,const char* anchorName,const char* swingName){
 // Keep the exact donor BSDismember hierarchy. Populate all three
 // representations of SSE skinning: NiSkinData, partition palette and
 // per-vertex GPU stream. UpdateSkinPartitions reads only NiSkinData
 // to build the palette, so GPU weights alone leave a palette of size 0.
 auto& h=f.GetHeader();
 auto* si=h.GetBlock<BSDismemberSkinInstance>(s->SkinInstanceRef());
 assert(si);
 auto* data=h.GetBlock<NiSkinData>(si->dataRef);
 auto* geo=dynamic_cast<BSTriShape*>(s);
 assert(si&&geo&&data&&data->numBones==1&&si->targetRef.index==f.GetBlockID(f.GetRootNode()));
 assert(si->boneRefs.GetSize()==1);
 si->boneRefs.SetBlockRef(0,f.GetBlockID(f.FindBlockByName<NiNode>(fixed?anchorName:swingName)));
 assert(si->boneRefs.GetBlockRef(0)!=NIF_NPOS);
 f.SetShapeTransformGlobalToSkin(s,MatTransform());
 f.SetShapeTransformSkinToBone(s,0,a.InverseTransform());
 data->hasVertWeights=1;
 auto& w=data->bones[0];
 w.numVertices=geo->GetNumVertices();
 w.vertexWeights.clear();w.vertexWeights.reserve(w.numVertices);
 for(uint16_t j=0;j<geo->GetNumVertices();j++){
  w.vertexWeights.emplace_back(j,1.0f);
  auto& v=geo->vertData[j];
  v.weights[0]=1;v.weights[1]=v.weights[2]=v.weights[3]=0;
  v.weightBones[0]=v.weightBones[1]=v.weightBones[2]=v.weightBones[3]=0;
 }
 f.SetDefaultPartition(s);
 si->partitions[0].partID=39;
 f.UpdateSkinPartitions(s);
 auto b=s->GetBounds();b.center=a.InverseTransform().ApplyTransform(b.center);
 assert(f.SetShapeBoneBounds(s->name.get(),0,b));
}

int main(int ac,char** av){
 assert(ac==6); const bool nord=std::string(av[4])=="Nordic", lit=std::string(av[5])=="ON"; NifFile n{fs::path(av[1])}, donor{fs::path(av[2])};
 assert(n.IsValid()&&!n.HasUnknown()&&n.IsSSECompatible()&&donor.IsValid());
 auto ref=donor.FindBlockByName<NiShape>("SHIELD");
 auto mark=donor.FindBlockByName<NiStringExtraData>("Prn");
 assert(ref&&mark&&mark->stringData.get()=="SHIELD");
 const std::string ap=nord?"DWL_Nordic_SMP_Anchor":"DWL_SMP_Anchor",sw=nord?"DWL_Nordic_SMP_Swing":"DWL_SMP_Swing",pel="NPC Pelvis [Pelv]";
 const std::string oldClip=nord?"DWL_Nordic_BeltClip":"DWL_Test_BeltClip",oldFlame=nord?"DWL_Nordic_EmbeddedFlame056":"DWL_Iron_EmbeddedFlame056";
 const std::string ap2="DWL_Held_SMP_Anchor",sw2="DWL_Held_SMP_Swing",heat="DWL_Held_EmbeddedFlame";
 auto a=world(n,ap), b=world(n,sw); auto clip=n.FindBlockByName<BSTriShape>(oldClip);assert(clip);
 auto axis=a.InverseTransform().ApplyTransform(verts(n,clip)[0]);axis.z=0;axis.Normalize();
 const auto R=rotate(Vector3(0,0,1),std::atan2(axis.y,axis.x));
 assert(a.rotation==b.rotation&&a.translation.DistanceTo(b.translation)<1e-4f);
 const Vector3 grip{4,3.40f,2};
 MatTransform legacy;legacy.rotation=a.rotation*R;legacy.translation=a.translation;
 MatTransform rig;rig.rotation=Matrix3(1,0,0,0,0,1,0,-1,0);
 rig.translation=grip-rig.rotation*Vector3(0,0,3.15f);
 constexpr float drop=2.20f;
 MatTransform lowerRig=rig;lowerRig.translation=rig.ApplyTransform(Vector3(0,0,-drop));
 MatTransform pivot=lowerRig;pivot.translation=lowerRig.ApplyTransform(Vector3(0,0,.055f));
 const auto U=lowerRig.ComposeTransforms(legacy.InverseTransform());
 // A single closed ring is grasped at its actual crown and threaded into the swinging eye.
 Art bar;std::vector<Vector3> ring;
 for(int i=0;i<64;i++){const auto q=2*kPi*i/64;ring.emplace_back(1.55f*std::cos(q),0,.435f+2.715f*std::sin(q));}
 assert(rig.ApplyTransform(ring.at(16)).DistanceTo(grip)<2e-5f);
 tube(bar,ring,.24f,true,Vector3(0,1,0));
 for(auto& v:bar.p)v=rig.ApplyTransform(v);
 for(auto& v:bar.n)v=rig.rotation*v;
 if(nord)for(auto& v:bar.uv){v.u=.063f+.17f*std::clamp(v.u,0.f,1.f);v.v=.07f+.17f*std::clamp(v.v,0.f,1.f);}
 clip->Create(n.GetHeader().GetVersion(),&bar.p,&bar.t,&bar.uv,&bar.n);
 for(auto s:n.GetShapes()){
  if(s==clip)continue;
  auto v=verts(n,s);for(auto& q:v)q=U.ApplyTransform(q);
  n.SetVertsForShape(s,v);rotateBasis(n,s,U.rotation);
  auto bound=s->GetBounds();bound.center=U.ApplyTransform(bound.center);s->SetBounds(bound);
  auto bn=bone(n,s);assert(bn==ap||bn==sw);
  const auto newBind=pivot.InverseTransform();
  n.SetShapeTransformSkinToBone(s,0,newBind);
  auto bb=bound;bb.center=newBind.ApplyTransform(bb.center);
  assert(n.SetShapeBoneBounds(s->name.get(),0,bb));
  auto* si=n.GetHeader().GetBlock<BSDismemberSkinInstance>(s->SkinInstanceRef());
  assert(si&&si->partitions.size()==1);si->partitions[0].partID=39;
 }
 assert(n.SetNodeTransformToParent(pel,MatTransform()));
 assert(n.SetNodeTransformToParent(ap,pivot));
 assert(n.SetNodeTransformToParent(sw,pivot));
 n.SetNodeName(n.GetBlockID(n.FindBlockByName<NiNode>(pel)),"DWL_Held_Grip");
 auto* shield=n.AddNode("SHIELD",MatTransform(),n.GetRootNode());assert(shield);
 n.SetParentNode(n.FindBlockByName<NiNode>("DWL_Held_Grip"),shield);
 n.SetNodeName(n.GetBlockID(n.FindBlockByName<NiNode>(ap)),ap2);
 n.SetNodeName(n.GetBlockID(n.FindBlockByName<NiNode>(sw)),sw2);
 clip->name.get()="DWL_Held_ForgedGrip";
 skin(n,clip,pivot,true,ap2.c_str(),sw2.c_str());
 auto* f=n.FindBlockByName<NiShape>(oldFlame);assert(bool(f)==lit);if(f)f->name.get()=heat;
 auto* cfg=n.FindBlockByName<NiStringExtraData>("HDT Skinned Mesh Physics Object");assert(cfg);
 const std::string cfgpath="SKSE\\Plugins\\hdtSkinnedMeshConfigs\\DWL_Held.xml";
 cfg->stringData.get()=cfgpath;
 auto marker=std::make_unique<NiStringExtraData>();marker->name.get()="Prn";marker->stringData.get()="SHIELD";
 n.AssignExtraData(n.GetRootNode(),std::move(marker));
 fs::path out=av[3];fs::create_directories(out.parent_path());assert(n.Save(out,NifSaveOptions{false,false})==0);
 NifFile g(out),old{fs::path(av[1])};
 assert(g.IsValid()&&g.IsSSECompatible()&&!g.HasUnknown());
 assert(!g.FindBlockByName<NiShape>(oldClip)&&!g.FindBlockByName<NiNode>(pel));
 assert(g.FindBlockByName<NiStringExtraData>("Prn")->stringData.get()=="SHIELD");
 assert(g.FindBlockByName<NiStringExtraData>("HDT Skinned Mesh Physics Object")->stringData.get()==cfgpath);
 assert(world(g,ap2).translation.DistanceTo(pivot.translation)<2e-5f&&world(g,sw2).translation.DistanceTo(pivot.translation)<2e-5f);
 assert(rig.ApplyTransform(Vector3(0,0,3.15f)).DistanceTo(grip)<2e-5f);
 assert(pivot.translation.DistanceTo(Vector3(4,-1.895f,2))<2e-5f);
 assert((pivot.rotation*Vector3(0,0,-1)).DistanceTo(Vector3(0,-1,0))<2e-5f);
 assert(g.GetShapes().size()==old.GetShapes().size());
 assert(g.GetParentNode(g.FindBlockByName<NiNode>("DWL_Held_Grip"))==g.FindBlockByName<NiNode>("SHIELD"));
 for(auto s:g.GetShapes()){
  auto nm=s->name.get();bool flame=nm==heat;
  auto orig=old.FindBlockByName<NiShape>(flame?oldFlame:nm=="DWL_Held_ForgedGrip"?oldClip:nm);assert(orig&&s->flags==orig->flags);
  auto x=verts(old,orig),y=verts(g,s); const bool rigid=nm=="DWL_Held_ForgedGrip"; if(!rigid)assert(x.size()==y.size());
  auto bn=bone(g,s);assert(bn==(rigid?ap2:sw2));
  auto ib=inv(g,s),bw=world(g,bn);
  std::unordered_map<uint16_t,float> w;assert(g.GetShapeBoneWeights(s,0,w)==y.size());
  std::vector<Vector2> uv,ou;assert(g.GetUvsForShape(s,uv));if(!rigid){assert(old.GetUvsForShape(orig,ou)&&uv.size()==ou.size());
  for(size_t i=0;i<uv.size();i++) assert(uv[i]==ou[i]);}
  for(size_t i=0;i<y.size();i++){
   assert(w.at(i)==1);if(!rigid)assert(y[i].DistanceTo(U.ApplyTransform(x[i]))<1e-3f);
   assert(bw.ApplyTransform(ib.ApplyTransform(y[i])).DistanceTo(y[i])<1e-3f);
  }
  auto* si=g.GetHeader().GetBlock<BSDismemberSkinInstance>(s->SkinInstanceRef());assert(si&&si->partitions.size()==1&&si->partitions[0].partID==39);
  if(flame){auto* sh=g.GetShader(s);auto* osh=old.GetShader(orig);assert(bn==sw2&&sh&&osh&&sh->controllerRef.IsEmpty()==osh->controllerRef.IsEmpty());assert(s->GetBounds().center.DistanceTo(U.ApplyTransform(orig->GetBounds().center))<1e-3f);}
 }
 std::cout<<"PASS SHIELD crown/pivot/down, CPU and GPU skin bind, UV, slot39 and flame\n";
}
