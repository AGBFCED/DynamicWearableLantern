#include "NifFile.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>
using namespace nifly;namespace fs=std::filesystem;
std::vector<Vector3> verts(NifFile& f,NiShape* s){std::vector<Vector3> a;assert(f.GetVertsForShape(s,a)&&!a.empty());return a;}
int main(int ac,char** av){
 assert(ac==3);NifFile n{fs::path(av[1])};assert(n.IsValid()&&n.IsSSECompatible()&&!n.HasUnknown());
 auto* g=n.FindBlockByName<NiShape>("DWL_Test_BeltClip");
 const bool nord=!g;if(nord)g=n.FindBlockByName<NiShape>("DWL_Nordic_BeltClip");assert(g);
 const auto anchor=nord?"DWL_Nordic_SMP_Anchor":"DWL_SMP_Anchor";
 MatTransform a;assert(n.GetNodeTransformToGlobal(anchor,a));
 auto v=verts(n,g);std::vector<Triangle> tris;assert(g->GetTriangles(tris)&&tris.size()==90);
 const auto t0=tris[80];int cap=-1;
 for(int j:{t0.p1,t0.p2,t0.p3}){
  bool all=true;
  for(size_t k=81;k<90;k++)all&=(tris[k].p1==j||tris[k].p2==j||tris[k].p3==j);
  if(all){assert(cap<0);cap=j;}
 }
 assert(cap>=0);
 const auto ia=a.InverseTransform();auto u=ia.ApplyTransform(v[cap]);const float capZ=u.z;u.z=0;
 assert(std::abs(u.DistanceTo(Vector3())-7.54f)<.002f);u.Normalize();const auto d=a.rotation*u,up=a.rotation*Vector3(0,0,1);int changed=0;
 for(auto& p:v){
  const float t=std::clamp((ia.ApplyTransform(p).dot(u)-2.18f)/5.36f,0.f,1.f);
  if(t>0){const float blend=t*t*(3.f-2.f*t);p+=(d*(10.36f*blend)+up*(1.35f*blend*blend))*a.scale;++changed;}
 }
 assert(changed==67&&v.size()-changed==14);n.SetVertsForShape(g,v);g->UpdateBounds();
 auto bb=g->GetBounds();MatTransform ib;assert(n.GetShapeTransformSkinToBone(g,0,ib));
 bb.center=ib.ApplyTransform(bb.center);bb.radius*=std::abs(ib.scale);
 assert(n.SetShapeBoneBounds(g->name.get(),0,bb));
 const fs::path out=av[2];fs::create_directories(out.parent_path());assert(n.Save(out,NifSaveOptions{false,false})==0);
 NifFile final(out),orig{fs::path(av[1])};assert(final.IsValid()&&final.GetShapes().size()==orig.GetShapes().size());
 const auto name=g->name.get();
 for(auto* from:orig.GetShapes()){
  auto* to=final.FindBlockByName<NiShape>(from->name.get());assert(to&&from->flags==to->flags);
  const auto ov=verts(orig,from),fv=verts(final,to);
  if(from->name.get()!=name){assert(ov==fv);continue;}
  assert(std::abs(ia.ApplyTransform(fv[cap]).dot(u)-17.90f)<.002f);
  assert(std::abs(ia.ApplyTransform(fv[cap]).z-(capZ+1.35f))<.002f);
  for(size_t i=0;i<ov.size();++i){
   const auto x=ia.ApplyTransform(ov[i]),y=ia.ApplyTransform(fv[i]);
   if(x.dot(u)<=2.18f)assert(x.DistanceTo(y)<.002f);
   assert(y.z-x.z>=-.002f&&y.z-x.z<=1.352f);
  }
  std::vector<Vector2> uv1,uv2;
  assert(orig.GetUvsForShape(from,uv1)&&final.GetUvsForShape(to,uv2)&&uv1.size()==uv2.size());
  for(size_t j=0;j<uv1.size();++j)assert(uv1[j].u==uv2[j].u&&uv1[j].v==uv2[j].v);
  std::vector<Triangle> q;assert(to->GetTriangles(q)&&q==tris);
  std::unordered_map<uint16_t,float> w1,w2;
  assert(orig.GetShapeBoneWeights(from,0,w1)==final.GetShapeBoneWeights(to,0,w2)&&w1==w2);
 }
 std::cout<<"PASS waist belt reach 5.60 to 15.96 units with small rise, root and other shapes unchanged "<<out<<"\n";
}
