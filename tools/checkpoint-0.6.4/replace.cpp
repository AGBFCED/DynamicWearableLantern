#include "NifFile.hpp"
#include "bhk.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <unordered_map>
using namespace nifly;namespace fs=std::filesystem;
constexpr const char* anchor="DWL_SMP_Anchor"; constexpr const char* swing="DWL_SMP_Swing";
constexpr const char* flame="DWL_Iron_EmbeddedFlame056";
constexpr std::array<const char*,3> W={"BackRight","FrontRight","FrontLeft"};
constexpr std::array<const char*,5> R={"Dunmer","Altmer","Dwemer","Khajiit","Argonian"};
const std::string texroot="textures\\DWL\\Racial\\";
struct Art {
 std::string material; std::vector<Vector3> p,n; std::vector<Vector2> uv;
 std::vector<Triangle> t; float metal=0,rough=0;
};
#include "keyring.hpp"
bool keeper(std::string nm){return nm=="DWL_Test_BeltClip";}
constexpr auto eye="DWL_Racial_HingedEye";
MatTransform world(NifFile& n,const char* x){MatTransform r;assert(n.GetNodeTransformToGlobal(x,r));return r;}
std::vector<Art> load(fs::path file){
 std::ifstream in(file); size_t len;assert(in>>len&&len<50);std::vector<Art> out(len);
 for(auto& u:out){size_t n,t;assert(in>>u.material>>n>>t>>u.metal>>u.rough&&n>3&&n<65536&&t>2&&t<65536);
  u.p.resize(n);u.n.resize(n);u.uv.resize(n);u.t.resize(t);
  for(size_t i=0;i<n;i++)assert(in>>u.p[i].x>>u.p[i].y>>u.p[i].z>>u.n[i].x>>u.n[i].y>>u.n[i].z>>u.uv[i].u>>u.uv[i].v);
  for(auto& k:u.t)assert(in>>k.p1>>k.p2>>k.p3&&k.p1<n&&k.p2<n&&k.p3<n);
 }
 return out;
}
void texture(NifFile& f,NiShape* s,std::string path){f.SetTextureSlot(s,path,0);}
void skin(NifFile& f,NiShape* s,const MatTransform& a,bool fixed,const char* anchorName=anchor,const char* swingName=swing){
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
 si->partitions[0].partID=55;
 f.UpdateSkinPartitions(s);
 auto b=s->GetBounds();b.center=a.InverseTransform().ApplyTransform(b.center);
 assert(f.SetShapeBoneBounds(s->name.get(),0,b));
}
// Keep the proven removable clutter physics block chain; replace its old
// Nordic hull with a small 8-sided prism fitted to each new floor model.
void worldCollision(NifFile& f,int kind,float radius,float top){
 constexpr float havokUnits=69.99125f, pi=3.14159265f;
 const float mass[]={.55f,.40f,.85f,.50f,.45f};
 auto& h=f.GetHeader(); auto* root=f.GetRootNode();
 auto* co=h.GetBlock<bhkCollisionObject>(root->collisionRef.index);assert(co);
 auto* b=h.GetBlock<bhkRigidBody>(co->bodyRef.index);assert(b&&b->constraintRefs.GetSize()==0);
 auto* hull=h.GetBlock<bhkConvexVerticesShape>(b->shapeRef.index);assert(hull);
 float r=radius/havokUnits, z=top/havokUnits;
 hull->verts.resize(16);hull->normals.resize(10);
 hull->radius=.005f;
 for(int k=0;k<8;k++){
  auto a=(k+.5f)*pi/4, q=(k+1.f)*pi/4;
  hull->verts[k]=Vector4(r*std::cos(a),r*std::sin(a),0,0);
  hull->verts[k+8]=Vector4(r*std::cos(a),r*std::sin(a),z,0);
  hull->normals[k]=Vector4(std::cos(q),std::sin(q),0,-r*std::cos(pi/8));
 }
 hull->normals[8]=Vector4(0,0,-1,0);hull->normals[9]=Vector4(0,0,1,-z);
 b->center=Vector4(0,0,z*.5f,0);
 b->translation=Vector4();b->mass=mass[kind];b->restitution=.22f;
 for(auto &v:b->inertiaMatrix)v=0;
 b->inertiaMatrix[0]=b->inertiaMatrix[5]=b->mass*(3*r*r+z*z)/12.f;
 b->inertiaMatrix[10]=b->mass*r*r*.5f;
}
// Weld identical position/normal/UV tuples before skinning. Hard surface
// borders and atlas seams remain distinct; no simplified silhouette.
void weld(Art& a){
 std::map<std::array<long,8>,uint16_t> vertexIndex;Art b;
 b.material=a.material;b.rough=a.rough;b.metal=a.metal;
 std::vector<uint16_t> mapping;
 for(size_t i=0;i<a.p.size();i++){
  const auto p=a.p[i],n=a.n[i];const auto uv=a.uv[i];
  const auto w=[](float f){return std::lround(f*1e6f);};
  const std::array<long,8> k={w(p.x),w(p.y),w(p.z),w(n.x),w(n.y),w(n.z),w(uv.u),w(uv.v)};
  const auto [it,fresh]=vertexIndex.emplace(k,b.p.size());
  if(fresh){b.p.push_back(p);b.n.push_back(n);b.uv.push_back(uv);}
  mapping.push_back(it->second);
 }
 for(auto t:a.t){
  auto p=mapping[t.p1],q=mapping[t.p2],r=mapping[t.p3];
  if(p!=q&&q!=r&&r!=p)b.t.emplace_back(p,q,r);
 }
 a=std::move(b);
}
const std::string nordDiffuse="textures\\DWL\\Nordic\\Lantern1.dds";
const std::string nordNormal="textures\\DWL\\Nordic\\Lantern1_n.dds";
void assignMaterial(NifFile& f,NiShape* g,const Art& u,bool nordic,const fs::path& out,const fs::path& base){
 auto* m=dynamic_cast<BSLightingShaderProperty*>(f.GetShader(g));assert(m&&m->alpha==1&&m->shaderFlags2&SLSF2_ZBUFFER_WRITE);
 m->glossiness=std::max(19.f,65.f*(1-u.rough));
 m->specularStrength=.15f+u.metal*.80f;
 m->specularColor=nordic?Vector3(.72f,.73f,.74f):Vector3(.84f,.77f,.64f);
 std::string d,n;
 if(nordic){d=nordDiffuse;n=nordNormal;}
 else{
  d=texroot+u.material+".dds";
  if(fs::exists(base/"textures/DWL/Racial"/(u.material+"_n.dds"))||fs::exists(out/"textures/DWL/Racial"/(u.material+"_n.dds")))
   n=texroot+u.material+"_n.dds";
  else n="textures\\DWL\\flat_n.dds";
  assert(fs::exists(base/"textures/DWL/Racial"/(u.material+".dds"))||fs::exists(out/"textures/DWL/Racial"/(u.material+".dds")));
 }
 f.SetTextureSlot(g,d,0);f.SetTextureSlot(g,n,1);
}
int main(int ac,char**av){
 assert(ac==4);fs::path base=av[1], art=av[2], out=av[3];
 for(bool nordic:{true,false}){
  const std::string label=nordic?"NordKnot":"ImperialPatrol";
  const auto* anchorName=nordic?"DWL_Nordic_SMP_Anchor":anchor;
  const auto* swingName=nordic?"DWL_Nordic_SMP_Swing":swing;
  const auto* clipName=nordic?"DWL_Nordic_BeltClip":"DWL_Test_BeltClip";
  const auto* fName=nordic?"DWL_Nordic_EmbeddedFlame056":flame;
  const std::string metal=nordic?"NordIron":"ImperialTemperedIron";
  const auto AS=load(art/(nordic?"Nord.dwlgeo":"Imperial.dwlgeo"));
  float top=-1.f,rad=0.f,low=1e4;
  for(auto& u:AS)for(auto p:u.p){
   top=std::max(top,p.z);low=std::min(low,p.z);rad=std::max(rad,std::hypot(p.x,p.y)*shapeScale);
  }
  assert(low>-.015f&&top>2.16f&&top<2.34f&&rad<6.35f);
  for(int i=0;i<7;i++){
   const bool worn=i<6,lit=worn&&i%2;
   const std::string state=lit?"ON":"OFF";
   const std::string position=worn?W[i/2]:"World";
   const std::string sourceFile=!worn?"Nordic/World_OFF.nif":nordic?
     "Nordic/"+position+"_"+state+".nif":
     "DWL_Lantern_"+position+"_"+state+((i==1)?"_MaterialTest":"")+".nif";
   const std::string outputFile=(!worn&&!nordic)?"Imperial/World_OFF.nif":sourceFile;
   NifFile f(base/"meshes/DWL"/sourceFile);assert(f.IsValid()&&f.IsSSECompatible());
   auto orig=f.GetShapes();auto* donor=worn?f.FindBlockByName<NiShape>(nordic?"DWL_Nordic_Body":"DWL_Test_Roof"):orig.at(0);
   assert(donor&&!f.GetAlphaProperty(donor));
   MatTransform A=worn?world(f,anchorName):MatTransform(),S=worn?world(f,swingName):MatTransform();
   assert(A.translation.DistanceTo(S.translation)<.0002f);
   auto* clip=worn?f.FindBlockByName<NiShape>(clipName):nullptr;
   const auto toward=worn?A.InverseTransform().ApplyTransform(clip->GetBounds().center):Vector3(0,1,0);
   float yaw=std::atan2(toward.y,toward.x)-1.5707963267949f;
   auto orient=[&](Vector3 x){const auto c=std::cos(yaw),s=std::sin(yaw);return Vector3(c*x.x-s*x.y,s*x.x+c*x.y,x.z);};
   auto ph=f.FindBlockByName<NiShape>(fName);
   std::vector<Vector3> flameRef;
   if(lit)assert(ph&&f.GetVertsForShape(ph,flameRef)&&!flameRef.empty());
   for(auto* g:orig){
    if(g==donor||(lit&&g==ph))continue;
    f.DeleteShape(g);
   }
   if(!worn)worldCollision(f,nordic?2:1,rad,std::max(top*shapeScale,artOrigin+EyeZ+EyeR+EyeWire));
   auto stock=AS;
   stock.push_back(fittedEyeAt(metal,top*shapeScale-artOrigin,nordic?1.12f:1.07f));
   const auto keyIndex=stock.size()-1;
   if(worn){
    stock.push_back(fittedClip(0,Vector3(0,1,0)));
    stock.back().material=metal;
   }
   for(size_t j=0;j<stock.size();j++){
    auto& u=stock[j];weld(u);
    const bool hardware=j>=keyIndex,fixed=j>keyIndex;
    auto p=u.p,n=u.n;auto uv=u.uv;
    const auto target=fixed?A:S;
    for(auto& x:p){
     if(hardware){
      x=orient(x);if(!worn)x.z+=artOrigin;
     }else{
      x=x*shapeScale;if(worn)x.z-=artOrigin;
     }
     if(worn)x=target.ApplyTransform(x);
    }
    for(auto& x:n){
     if(hardware)x=orient(x);
     if(worn)x=target.rotation*x;
    }
    if(nordic&&hardware)for(auto& x:uv){
     x.u=.063f+.17f*std::clamp(x.u,0.f,1.f);
     x.v=.07f+.17f*std::clamp(x.v,0.f,1.f);
    }
    const auto nm=fixed?std::string(clipName):hardware?"DWL_"+label+"_Keyring":"DWL_"+label+"_"+u.material;
    auto* g=dynamic_cast<BSTriShape*>(f.CloneShape(donor,nm));assert(g&&!f.GetAlphaProperty(g));
    auto ver=f.GetHeader().GetVersion();
    g->Create(ver,&p,&u.t,&uv,&n);
    assignMaterial(f,g,u,nordic,out,base);
    if(worn)skin(f,g,target,fixed,anchorName,swingName);
   }
   f.DeleteShape(donor);
   auto dest=out/"meshes/DWL"/outputFile;fs::create_directories(dest.parent_path());
   f.DeleteUnreferencedBlocks<NiObject>();assert(f.Save(dest,NifSaveOptions{false,false})==0);
   NifFile got(dest);assert(got.IsValid()&&got.IsSSECompatible()&&!got.HasUnknown());
   assert(got.GetRootNode()->collisionRef.IsEmpty()==worn);
   assert(!got.FindBlockByName<NiShape>("DWL_Nordic_Body")&&!got.FindBlockByName<NiShape>("DWL_Test_Roof"));
   assert(!got.FindBlockByName<NiShape>("DWL_Nordic_Handle")&&!got.FindBlockByName<NiShape>("CandleLantern01:11"));
   if(worn)assert(world(got,anchorName).translation.DistanceTo(A.translation)<2e-5f);
   const auto cfg=got.FindBlockByName<NiStringExtraData>("HDT Skinned Mesh Physics Object");
   assert(bool(cfg)==worn);
   if(cfg)assert(cfg->stringData.get().find(nordic?"DWL_NordicLantern.xml":"DWL_Lantern.xml")!=std::string::npos);
   assert(got.GetShapes().size()==stock.size()+(lit?1:0));
   size_t tris=0;
   for(auto* g:got.GetShapes()){
    const auto nm=g->name.get();
    std::vector<Vector3> v;std::vector<Triangle> t;std::vector<Vector2> u;
    assert(got.GetVertsForShape(g,v)&&g->GetTriangles(t)&&got.GetUvsForShape(g,u)&&v.size()==u.size());
    tris+=t.size();
    if(nm==fName){assert(lit&&v==flameRef&&(g->flags&1));}
    else{
     assert(!got.GetAlphaProperty(g));
     auto* mat=dynamic_cast<BSLightingShaderProperty*>(got.GetShader(g));assert(mat&&mat->alpha==1&&(mat->shaderFlags2&SLSF2_ZBUFFER_WRITE));
     if(nordic){std::string a,b;got.GetTextureSlot(g,a,0);got.GetTextureSlot(g,b,1);assert(a==nordDiffuse&&b==nordNormal);}
    }
    if(worn){
     const auto* bone=nm==clipName?anchorName:swingName;
     std::vector<std::string> bones;assert(got.GetShapeBoneList(g,bones)==1&&bones[0]==bone);
     auto& h=got.GetHeader();auto* si=h.GetBlock<BSDismemberSkinInstance>(g->SkinInstanceRef());
     auto* p=h.GetBlock<NiSkinPartition>(si->skinPartitionRef);auto* d=h.GetBlock<NiSkinData>(si->dataRef);
     assert(si->partitions.size()==1&&si->partitions[0].partID==55&&p->partitions.size()==1&&p->partitions[0].bones==std::vector<uint16_t>{0});
     assert(d->hasVertWeights&&d->bones.size()==1&&d->bones[0].vertexWeights.size()==v.size());
     for(auto w:p->partitions[0].vertexWeights)assert(w.w1==1.f&&w.w2==0.f&&w.w3==0.f&&w.w4==0.f);
     const auto bw=world(got,bone);for(auto x:v)assert(bw.ApplyTransform(d->bones[0].boneTransform.ApplyTransform(x)).DistanceTo(x)<.0008f);
    }else assert(g->SkinInstanceRef()->IsEmpty());
   }
   assert(bool(got.FindBlockByName<NiShape>(fName))==lit);
   std::cout<<outputFile<<": "<<tris<<" triangles; unique authored body, atlas, slot and flame verified\n";
  }
 }
}
