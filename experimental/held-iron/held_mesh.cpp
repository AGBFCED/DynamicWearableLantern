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

int main(int ac,char** av){
 assert(ac==4); NifFile n{fs::path(av[1])}, donor{fs::path(av[2])};
 assert(n.IsValid()&&!n.HasUnknown()&&n.IsSSECompatible()&&donor.IsValid());
 auto ref=donor.FindBlockByName<NiShape>("SHIELD");
 auto mark=donor.FindBlockByName<NiStringExtraData>("Prn");
 assert(ref&&mark&&mark->stringData.get()=="SHIELD");
 const std::string ap="DWL_SMP_Anchor",sw="DWL_SMP_Swing",pel="NPC Pelvis [Pelv]";
 const std::string ap2="DWL_HeldIron_SMP_Anchor",sw2="DWL_HeldIron_SMP_Swing",heat="DWL_HeldIron_EmbeddedFlame";
 auto a=world(n,ap), b=world(n,sw); MatTransform T=ref->transform;
 T.scale=1; auto grip=T.translation; T.translation=grip-T.rotation*a.translation;
 auto clip=n.FindBlockByName<NiShape>("DWL_Test_BeltClip");assert(clip);n.DeleteShape(clip);
 for(auto s:n.GetShapes()){
  auto v=verts(n,s);for(auto& q:v)q=T.ApplyTransform(q);
  n.SetVertsForShape(s,v);rotateBasis(n,s,T.rotation);
  auto bound=s->GetBounds();bound.center=T.ApplyTransform(bound.center);s->SetBounds(bound);
  auto bn=bone(n,s);assert(bn==ap||bn==sw);
  n.SetShapeTransformSkinToBone(s,0,inv(n,s).ComposeTransforms(T.InverseTransform()));
 }
 assert(n.SetNodeTransformToParent(pel,MatTransform()));
 assert(n.SetNodeTransformToParent(ap,T.ComposeTransforms(a)));
 assert(n.SetNodeTransformToParent(sw,T.ComposeTransforms(b)));
 n.SetNodeName(n.GetBlockID(n.FindBlockByName<NiNode>(pel)),"DWL_HeldIron_Grip");
 n.SetNodeName(n.GetBlockID(n.FindBlockByName<NiNode>(ap)),ap2);
 n.SetNodeName(n.GetBlockID(n.FindBlockByName<NiNode>(sw)),sw2);
 auto* f=n.FindBlockByName<NiShape>("DWL_Iron_EmbeddedFlame056");assert(f&&f->flags&1);f->name.get()=heat;
 auto* cfg=n.FindBlockByName<NiStringExtraData>("HDT Skinned Mesh Physics Object");assert(cfg);
 const std::string cfgpath="SKSE\\Plugins\\hdtSkinnedMeshConfigs\\DWL_HeldIron.xml";
 cfg->stringData.get()=cfgpath;
 auto marker=std::make_unique<NiStringExtraData>();marker->name.get()="Prn";marker->stringData.get()="SHIELD";
 n.AssignExtraData(n.GetRootNode(),std::move(marker));
 fs::path out=av[3];fs::create_directories(out.parent_path());assert(n.Save(out,NifSaveOptions{false,false})==0);
 NifFile g(out),old{fs::path(av[1])};
 assert(g.IsValid()&&g.IsSSECompatible()&&!g.HasUnknown());
 assert(!g.FindBlockByName<NiShape>("DWL_Test_BeltClip")&&!g.FindBlockByName<NiNode>(pel));
 assert(g.FindBlockByName<NiStringExtraData>("Prn")->stringData.get()=="SHIELD");
 assert(g.FindBlockByName<NiStringExtraData>("HDT Skinned Mesh Physics Object")->stringData.get()==cfgpath);
 assert(world(g,ap2).translation.DistanceTo(grip)<2e-5f&&world(g,sw2).translation.DistanceTo(grip)<2e-5f);
 assert(g.GetShapes().size()+1==old.GetShapes().size());
 for(auto s:g.GetShapes()){
  auto nm=s->name.get();bool flame=nm==heat;
  auto orig=old.FindBlockByName<NiShape>(flame?"DWL_Iron_EmbeddedFlame056":nm);assert(orig&&s->flags==orig->flags);
  auto x=verts(old,orig),y=verts(g,s);assert(x.size()==y.size());
  auto bn=bone(g,s);assert(bn==ap2||bn==sw2);
  auto ib=inv(g,s),io=inv(old,orig),bw=world(g,bn);
  std::unordered_map<uint16_t,float> w;assert(g.GetShapeBoneWeights(s,0,w)==y.size());
  std::vector<Vector2> uv,ou;assert(g.GetUvsForShape(s,uv)==old.GetUvsForShape(orig,ou)&&uv.size()==ou.size());
  for(size_t i=0;i<uv.size();i++) assert(uv[i]==ou[i]);
  for(size_t i=0;i<x.size();i++){
   assert(y[i].DistanceTo(T.ApplyTransform(x[i]))<1e-3f&&w.at(i)==1);
   assert(ib.ApplyTransform(y[i]).DistanceTo(io.ApplyTransform(x[i]))<1e-3f);
   assert(bw.ApplyTransform(ib.ApplyTransform(y[i])).DistanceTo(y[i])<1e-3f);
  }
  if(flame){auto* sh=g.GetShader(s);assert(bn==sw2&&sh&&!sh->controllerRef.IsEmpty());assert(s->GetBounds().center.DistanceTo(T.ApplyTransform(orig->GetBounds().center))<1e-3f);}
 }
 std::cout<<"PASS held SHIELD reference, independent SMP bones, UV, bind, animated flame; no runtime activation\n";
}
