#include "NifFile.hpp"
#include <array>
#include <cassert>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
using namespace nifly;namespace fs=std::filesystem;
std::vector<Vector3> verts(NifFile& f,NiShape* s){std::vector<Vector3> a;assert(f.GetVertsForShape(s,a)&&!a.empty());return a;}
MatTransform bind(NifFile& f,NiShape* s){MatTransform t;assert(f.GetShapeTransformSkinToBone(s,0,t));return t;}
std::string bone(NifFile& f,NiShape* s){std::vector<std::string> a;assert(f.GetShapeBoneList(s,a)==1&&a.size()==1);return a[0];}
void orient(NifFile& f,NiShape* s,const Matrix3& r){
 std::vector<Vector3> x;
 if(auto nx=f.GetNormalsForShape(s)){x=*nx;for(auto& v:x)v=r*v;f.SetNormalsForShape(s,x);}
 if(f.GetTangentsForShape(s,x)){for(auto& v:x)v=r*v;f.SetTangentsForShape(s,x);}
 if(f.GetBitangentsForShape(s,x)){for(auto& v:x)v=r*v;f.SetBitangentsForShape(s,x);}
}
int main(int ac,char** av){
 assert(ac==4);NifFile n{fs::path(av[1])},src{fs::path(av[1])};
 assert(n.IsValid()&&n.IsSSECompatible()&&!n.HasUnknown());
 const bool anchor=std::string(av[3])=="Anchor";
 const std::string target=anchor?"DWL_Held_SMP_Anchor":"DWL_Held_SMP_Swing";
 auto* root=n.GetRootNode();root->transform=MatTransform();root->extraDataRefs.Clear();root->flags&=~1u;
 auto shapes=n.GetShapes();unsigned count=0;
 // Drop unwanted shapes by exact name first, since nifly rewrites block IDs.
 std::vector<std::string> remove;
 for(auto* s:shapes)if(s->name.get()=="DWL_Held_EmbeddedFlame"||bone(n,s)!=target)remove.push_back(s->name.get());
 for(const auto& name:remove){auto* s=n.FindBlockByName<NiShape>(name);assert(s);n.DeleteShape(s);}
 for(auto* s:n.GetShapes()){
  auto t=bind(n,s);auto v=verts(n,s);for(auto& p:v)p=t.ApplyTransform(p);
  n.SetVertsForShape(s,v);orient(n,s,t.rotation);n.DeleteSkinning(s);
  s->transform=MatTransform();s->extraDataRefs.Clear();s->flags&=~1u;n.SetParentNode(s,root);s->UpdateBounds();++count;
 }
 assert((anchor&&count==1)||(!anchor&&count>=4&&count<=6));
 for(auto id:{"DWL_Held_SMP_Anchor","DWL_Held_SMP_Swing","DWL_Held_Grip","SHIELD"}){assert(n.CanDeleteNode(id));n.DeleteNode(id);}
 const fs::path out=av[2];fs::create_directories(out.parent_path());assert(n.Save(out,NifSaveOptions{true,false})==0);
 NifFile d(out);assert(d.IsValid()&&d.GetShapes().size()==count&&!d.HasUnknown());
 assert(d.GetRootNode()->extraDataRefs.GetSize()==0&&d.GetRootNode()->transform.translation==Vector3());
 assert(!d.FindBlockByName<NiStringExtraData>("HDT Skinned Mesh Physics Object")&&!d.FindBlockByName<NiStringExtraData>("Prn"));
 for(auto* s:d.GetShapes()){
  auto* orig=src.FindBlockByName<NiShape>(s->name.get());assert(orig&&bone(src,orig)==target);
  assert(d.GetParentNode(s)==d.GetRootNode()&&s->SkinInstanceRef()->IsEmpty());
  const auto* sh=dynamic_cast<BSLightingShaderProperty*>(d.GetShader(s));
  const auto* oh=dynamic_cast<BSLightingShaderProperty*>(src.GetShader(orig));assert(sh&&oh);
  assert((sh->shaderFlags1&SLSF1_SKINNED)==0&&(sh->shaderFlags1|SLSF1_SKINNED)==oh->shaderFlags1&&sh->shaderFlags2==oh->shaderFlags2);
  assert(!d.GetAlphaProperty(s)&&!(s->flags&1u));
  auto p=verts(src,orig),q=verts(d,s);auto inv=bind(src,orig);assert(p.size()==q.size());
  for(size_t i=0;i<p.size();++i)assert(inv.ApplyTransform(p[i]).DistanceTo(q[i])<.001f);
  std::vector<Vector2> uv1,uv2;assert(src.GetUvsForShape(orig,uv1)&&d.GetUvsForShape(s,uv2)&&uv1.size()==uv2.size());
  for(size_t i=0;i<uv1.size();++i)assert(uv1[i].u==uv2[i].u&&uv1[i].v==uv2[i].v);
  std::vector<Triangle> t1,t2;assert(orig->GetTriangles(t1)&&s->GetTriangles(t2)&&t1==t2);
  for(unsigned i=0;i<9;i++){std::string a,b;src.GetTextureSlot(orig,a,i);d.GetTextureSlot(s,b,i);assert(a==b);}
 }
 std::cout<<"PASS skinless "<<(anchor?"anchor ":"swing ")<<count<<" shapes "<<out<<"\n";
}
