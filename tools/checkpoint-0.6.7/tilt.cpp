#include "NifFile.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>
using namespace nifly;
namespace fs=std::filesystem;
constexpr float pi=3.14159265358979f, degrees=10.f, eyeZ=-.55f;
constexpr std::array<const char*,3> pos={"BackRight","FrontRight","FrontLeft"};
constexpr std::array<const char*,7> families={"Imperial","Nordic","Dunmer","Altmer","Dwemer","Khajiit","Argonian"};
std::vector<Vector3> points(NifFile& f,NiShape* g){
 std::vector<Vector3> p; assert(g&&f.GetVertsForShape(g,p)&&!p.empty());return p;
}
int main(int argc,char** argv){
 assert(argc==3);fs::path src=argv[1],out=argv[2];
 for(std::string family:families)for(std::string slot:pos)for(std::string state:{"OFF","ON"}){
  bool nord=family=="Nordic",lit=state=="ON",iron=family=="Imperial";
  const std::string name=slot+"_"+state;
  const std::string path=iron?"DWL_Lantern_"+name+(name=="BackRight_ON"?"_MaterialTest":"")+".nif":family+"/"+name+".nif";
  const std::string clip=nord?"DWL_Nordic_BeltClip":"DWL_Test_BeltClip", prefix=nord?"DWL_Nordic_SMP_":"DWL_SMP_";
  NifFile f(src/path), ref(src/path);assert(f.IsValid()&&f.IsSSECompatible()&&!f.HasUnknown());
  MatTransform a,s;
  assert(f.GetNodeTransformToGlobal(prefix+"Anchor",a)&&f.GetNodeTransformToGlobal(prefix+"Swing",s));
  assert(a.translation.DistanceTo(s.translation)<1e-4f&&a.rotation==s.rotation);
  auto* sb=f.FindBlockByName<NiNode>(prefix+"Swing"); assert(sb);
  auto* gclip=f.FindBlockByName<NiShape>(clip);assert(gclip);
  // v0.6.6's first fixed-ring vertex is on the local +X radial edge.
  const auto p0=a.InverseTransform().ApplyTransform(points(f,gclip)[0]);
  const float yaw=std::atan2(p0.y,p0.x);assert(std::abs(std::hypot(p0.x,p0.y)-.846f)<.002f);
  const Vector3 axis(a.rotation*Vector3(std::cos(yaw),std::sin(yaw),0.f)); 
  const Vector3 up=a.rotation*Vector3(0.f,0.f,1.f),in=up.cross(axis);
  const auto pivot=s.ApplyTransform(Vector3(0.f,0.f,eyeZ));
  const float C=std::cos(degrees*pi/180.f), S=std::sin(degrees*pi/180.f);
  auto dir=[&](Vector3 u){return u*C+axis.cross(u)*S+axis*(axis.dot(u)*(1.f-C));};
  auto pt=[&](Vector3 p){return pivot+dir(p-pivot);};
  assert((pt(pivot-up*19.f)-pivot).dot(in)>3.29f);
  std::cerr<<path<<" p0 "<<p0.x<<","<<p0.y<<","<<p0.z<<" in "<<in.x<<","<<in.y<<","<<in.z<<" pivot "<<pivot.x<<","<<pivot.y<<"\n";
  int moving=0,flames=0; float flameShift=0;
  for(auto* shape:f.GetShapes()){
   const auto n=shape->name.get();
   auto* si=f.GetHeader().GetBlock<BSDismemberSkinInstance>(shape->SkinInstanceRef());
   assert(si&&si->boneRefs.GetSize()==1);
   if(n==clip){assert(si->boneRefs.GetBlockRef(0)==f.GetBlockID(f.FindBlockByName<NiNode>(prefix+"Anchor")));continue;}
   assert(si->boneRefs.GetBlockRef(0)==f.GetBlockID(sb));++moving;
   auto p=points(f,shape);for(auto& v:p)v=pt(v);f.SetVertsForShape(shape,p);
   if(shape->HasNormals()){
    auto v=*f.GetNormalsForShape(shape); assert(v.size()==p.size());
    for(auto& x:v)x=dir(x);f.SetNormalsForShape(shape,v);
   }
   if(shape->HasTangents()){
    auto v=*f.GetTangentsForShape(shape),w=*f.GetBitangentsForShape(shape);
    assert(v.size()==p.size()&&w.size()==p.size());
    for(auto& x:v)x=dir(x);for(auto& x:w)x=dir(x);
    f.SetTangentsForShape(shape,v);f.SetBitangentsForShape(shape,w);
   }
   auto b=shape->GetBounds();const auto before=b.center;
   b.center=pt(b.center);shape->SetBounds(b);
   if(n.find("_EmbeddedFlame056")!=std::string::npos){
    ++flames;flameShift=(b.center-before).dot(in);assert(flameShift>1.7f&&flameShift<3.f);
   }
   BoundingSphere bb;MatTransform bind;
   assert(f.GetShapeBoneBounds(shape,0,bb)&&f.GetShapeTransformSkinToBone(shape,0,bind));
   bb.center=bind.ApplyTransform(pt(bind.InverseTransform().ApplyTransform(bb.center)));
   assert(f.SetShapeBoneBounds(n,0,bb));
  }
  assert(moving>=4&&flames==int(lit));
  fs::create_directories((out/path).parent_path());assert(f.Save(out/path,NifSaveOptions{false,false})==0);
  NifFile got(out/path);assert(got.IsValid()&&!got.HasUnknown()&&got.IsSSECompatible());
  assert(got.GetShapes().size()==ref.GetShapes().size());
  MatTransform gotA,gotS;
  assert(got.GetNodeTransformToGlobal(prefix+"Anchor",gotA)&&got.GetNodeTransformToGlobal(prefix+"Swing",gotS));
  assert(gotA.rotation==a.rotation&&gotS.rotation==s.rotation&&gotA.translation==a.translation&&gotS.translation==s.translation);
  for(auto* old:ref.GetShapes()){
   auto* now=got.FindBlockByName<NiShape>(old->name.get());assert(now&&now->flags==old->flags);
   bool fixed=old->name.get()==clip;
   auto v0=points(ref,old),v1=points(got,now); assert(v0.size()==v1.size());
   for(size_t i=0;i<v0.size();++i)assert(v1[i].DistanceTo(fixed?v0[i]:pt(v0[i]))<.00015f);
   assert(now->GetBounds().center.DistanceTo(fixed?old->GetBounds().center:pt(old->GetBounds().center))<.00015f);
   assert(std::abs(now->GetBounds().radius-old->GetBounds().radius)<.0001f);
   std::vector<Triangle> t0,t1; assert(old->GetTriangles(t0)&&now->GetTriangles(t1)&&t0==t1);
   std::vector<Vector2> uv0,uv1; assert(ref.GetUvsForShape(old,uv0)==got.GetUvsForShape(now,uv1)&&uv0.size()==uv1.size()); for(size_t i=0;i<uv0.size();++i)assert(uv0[i]==uv1[i]);
   assert(bool(got.GetAlphaProperty(now))==bool(ref.GetAlphaProperty(old)));
   MatTransform b0,b1;assert(ref.GetShapeTransformSkinToBone(old,0,b0)&&got.GetShapeTransformSkinToBone(now,0,b1));
   assert(b0.translation==b1.translation&&b0.rotation==b1.rotation&&b0.scale==b1.scale);
   auto* si=got.GetHeader().GetBlock<BSDismemberSkinInstance>(now->SkinInstanceRef());assert(si&&si->boneRefs.GetSize()==1);
   assert(si->boneRefs.GetBlockRef(0)==got.GetBlockID(got.FindBlockByName<NiNode>(prefix+(fixed?"Anchor":"Swing"))));
   auto* d=got.GetHeader().GetBlock<NiSkinData>(si->dataRef);
   auto* p=got.GetHeader().GetBlock<NiSkinPartition>(si->skinPartitionRef);
   auto* geo=dynamic_cast<BSTriShape*>(now);
   assert(d&&p&&geo&&d->hasVertWeights&&d->bones[0].vertexWeights.size()==v1.size());
   for(auto& v:geo->vertData)assert(v.weights[0]==1.f&&v.weights[1]==0.f&&v.weightBones[0]==0);
   for(auto& part:p->partitions){
    assert(part.bones==std::vector<uint16_t>{0});
    for(auto w:part.vertexWeights)assert(w.w1==1.f&&w.w2==0.f&&w.w3==0.f&&w.w4==0.f);
   }
  }
  std::cout<<path<<": "<<moving<<" swing shapes tilted inward "<<degrees<<" deg, fixed hook and bind poses unchanged; flame shift "<<flameShift<<std::endl;
 }
}
