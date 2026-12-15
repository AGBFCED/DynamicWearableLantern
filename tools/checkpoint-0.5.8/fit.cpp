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
bool ring(const std::string& nm) { return nm=="DWL_Nordic_RingBracket" || nm=="DWL_Nordic_FixedRing"; }
int main(int ac,char** av){
 assert(ac==3); fs::path src=av[1], dst=av[2];
 for(const auto& entry:fs::recursive_directory_iterator(src/"meshes/DWL")){
  if(!entry.is_regular_file()||entry.path().extension()!=".nif")continue;
  auto rel=fs::relative(entry.path(),src);auto fn=rel.filename().string();
  bool nordic=rel.parent_path().filename()=="Nordic",front=fn.find("Front")!=std::string::npos;
  if(!front)continue;
  NifFile n(entry.path());assert(n.IsValid()&&!n.HasUnknown()&&n.IsSSECompatible());
  const auto root=n.GetRootNode();assert(root&&root->collisionRef.IsEmpty());
  std::string stem=nordic?"DWL_Nordic_":"DWL_";
  auto anchor=stem+"SMP_Anchor",swing=stem+"SMP_Swing";
  auto a=world(n,anchor),b=world(n,swing);assert(a.translation.DistanceTo(b.translation)<1e-4f);
  const Vector3 p=a.translation;
  Vector3 u(p.x,p.y,0);u.Normalize();
  MatTransform T;
  if(front){
   // Preserve the fitted lean; move the complete rig, both ON and OFF.
   T.translation=u*(-1.5f);
   auto parent=world(n,"NPC Pelvis [Pelv]").InverseTransform();
   assert(n.SetNodeTransformToParent(anchor,parent.ComposeTransforms(T.ComposeTransforms(a))));
   assert(n.SetNodeTransformToParent(swing,parent.ComposeTransforms(T.ComposeTransforms(b))));
  }
  for(auto s:n.GetShapes()){
   std::string nm=s->name.get();
   assert(s->transform.translation.DistanceTo(Vector3())<1e-6f&&s->transform.rotation==Matrix3()&&s->transform.scale==1);
   if(front){
    auto v=verts(n,s);for(auto& q:v)q=T.ApplyTransform(q);
    n.SetVertsForShape(s,v); rotateBasis(n,s,T.rotation);
    auto bound=s->GetBounds();bound.center=T.ApplyTransform(bound.center);s->SetBounds(bound);
    n.SetShapeTransformSkinToBone(s,0,inv(n,s).ComposeTransforms(T.InverseTransform()));
   }
  }
  auto target=dst/rel;fs::create_directories(target.parent_path());
  assert(n.Save(target,NifSaveOptions{false,false})==0);
  NifFile out(target),old(entry.path());assert(out.IsValid()&&!out.HasUnknown()&&out.IsSSECompatible());
  assert(out.GetShapes().size()==old.GetShapes().size());
  Vector3 expected=world(out,swing).ApplyTransform(Vector3(0,0,nordic?-14.7618942f:-12.6350021f));
  auto base=world(out,swing);
  std::cout<<std::setprecision(9)<<rel.string()<<" pivot ";print(std::cout,p)<<" -> ";print(std::cout,base.translation)<<" flame ";print(std::cout,expected)<<'\n';
  for(auto sh:out.GetShapes()){
   auto nm=sh->name.get();
   auto prev=old.FindBlockByName<NiShape>(nm);assert(prev&&sh->flags==prev->flags);
   auto bound=sh->GetBounds(), oldBound=prev->GetBounds();
   assert(bound.center.DistanceTo(T.ApplyTransform(oldBound.center))<2e-5f&&bound.radius==oldBound.radius);
   auto v=verts(out,sh),oldv=verts(old,prev);assert(v.size()==oldv.size());
   auto bs=bone(out,sh);assert(bs==bone(old,prev));
   auto si=out.GetHeader().GetBlock<BSDismemberSkinInstance>(sh->SkinInstanceRef());
   auto oi=old.GetHeader().GetBlock<BSDismemberSkinInstance>(prev->SkinInstanceRef());
   assert(si&&oi&&si->partitions.size()==oi->partitions.size());for(auto k:si->partitions)assert(k.partID==55);
   std::unordered_map<uint16_t,float> w;assert(out.GetShapeBoneWeights(sh,0,w)==v.size());
   MatTransform g;assert(out.GetShapeTransformGlobalToSkin(sh,g)&&g.rotation==Matrix3()&&g.scale==1&&g.translation.DistanceTo(Vector3())<1e-6f);
   auto s2b=inv(out,sh), os2b=inv(old,prev), b2m=world(out,bs);
   std::vector<Vector2> uv,ouv;assert(out.GetUvsForShape(sh,uv)==old.GetUvsForShape(prev,ouv)&&uv.size()==ouv.size());
   for(size_t j=0;j<uv.size();++j)assert(uv[j]==ouv[j]);
   for(std::size_t i=0;i<v.size();i++){
    assert(v[i].DistanceTo(T.ApplyTransform(oldv[i]))<0.0001f);
    assert(w.at(i)==1.f&&v[i].DistanceTo(b2m.ApplyTransform(s2b.ApplyTransform(v[i])))<0.0001f);
    assert(s2b.ApplyTransform(v[i]).DistanceTo(os2b.ApplyTransform(oldv[i]))<0.0001f);
   }
   if(nm.find("EmbeddedFlame056")!=std::string::npos)assert(bound.center.DistanceTo(expected)<0.002f);
  }
 }
}
