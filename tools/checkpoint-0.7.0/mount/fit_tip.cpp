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
std::vector<Vector3> verts(NifFile& n,NiShape* g){
 std::vector<Vector3> v;assert(g&&n.GetVertsForShape(g,v)&&!v.empty());return v;
}
std::vector<Triangle> tris(NiShape* g){
 std::vector<Triangle> ts;assert(g&&g->GetTriangles(ts));return ts;
}
constexpr std::array<const char*,7> fam={"Dunmer","Altmer","Dwemer","Khajiit","Argonian","Nordic","Imperial"};
int main(int ac,char**argv){
 assert(ac==4);fs::path base=argv[1],refs=argv[2],out=argv[3];
 const Art hook=fittedClip(0,Vector3(0,1,0),true,true,true),prev=fittedClip(0,Vector3(0,1,0),true,true);
 const std::size_t sharedRing=56*10*4+23*10*4+2*10*3;
 assert(sharedRing<hook.p.size()&&sharedRing<prev.p.size());
 for(size_t j=0;j<sharedRing;j++)assert(hook.p[j]==prev.p[j]);
 const auto yRange=[](const Art& a){float b=-1e6f;for(auto v:a.p)b=std::max(v.y,b);return b;};
 const auto gain=yRange(hook)-yRange(prev);assert(gain>1.35f&&gain<1.85f);
 std::cout<<"Existing fixed loop and split overlap unchanged. Distal return points inward; reach change "<<gain<<" model units. Both keyring wires untouched.\n";
 for(const auto r:fam)for(int i=0;i<6;i++){
  const std::string race=r;const bool nord=race=="Nordic",imperial=race=="Imperial",lit=i%2;
  const std::string state=lit?"ON":"OFF",pos=W[i/2];
  const std::string ironFn="DWL_Lantern_"+pos+"_"+state+((i==1)?"_MaterialTest":"")+".nif";
  const std::string rel=imperial?ironFn:race+"/"+pos+"_"+state+".nif";
  const std::string ref=nord?rel:ironFn;
  const auto* fixed=nord?"DWL_Nordic_SMP_Anchor":anchor;
  const auto* moving=nord?"DWL_Nordic_SMP_Swing":swing;
  const auto* clip=nord?"DWL_Nordic_BeltClip":"DWL_Test_BeltClip";
  NifFile n(base/"meshes/DWL"/rel),src(base/"meshes/DWL"/rel),old(refs/"meshes/DWL"/ref);
  assert(n.IsValid()&&n.IsSSECompatible()&&!n.HasUnknown()&&old.IsValid());
  auto* g=n.FindBlockByName<BSTriShape>(clip);auto* rg=old.FindBlockByName<NiShape>(clip);
  assert(g&&rg&&!n.GetAlphaProperty(g));
  const auto a=world(n,fixed),b=world(n,moving);const auto orig=world(old,fixed);
  const auto inward=orig.InverseTransform().ApplyTransform(rg->GetBounds().center);
  const float originalYaw=std::atan2(inward.y,inward.x)-1.5707963267949f;
  const auto existing=a.InverseTransform().ApplyTransform(verts(src,src.FindBlockByName<NiShape>(clip))[0]);
  const auto p0=prev.p[0];
  const float theta=std::atan2(existing.y,existing.x)-std::atan2(p0.y,p0.x);
  assert(std::cos(theta-originalYaw)>.985f);
  const float ca=std::cos(theta),sa=std::sin(theta);
  auto orient=[&](Vector3 p){return Vector3(ca*p.x-sa*p.y,sa*p.x+ca*p.y,p.z);};
  const auto physical=a.rotation*orient(Vector3(0,.30f,.03f));
  auto toward=Vector3(-a.translation.x,-a.translation.y,0);toward.Normalize();
  assert(physical.dot(toward)>.284f);
  auto ar=hook;weld(ar);
  for(auto& v:ar.p)v=a.ApplyTransform(orient(v));
  for(auto& v:ar.n)v=a.rotation*orient(v);
  if(nord)for(auto& x:ar.uv){
    x.u=.063f+.17f*std::clamp(x.u,0.f,1.f);
    x.v=.07f+.17f*std::clamp(x.v,0.f,1.f);
  }
  auto ver=n.GetHeader().GetVersion();g->Create(ver,&ar.p,&ar.t,&ar.uv,&ar.n);
  skin(n,g,a,true,fixed,moving);
  auto dst=out/"meshes/DWL"/rel;fs::create_directories(dst.parent_path());
  assert(n.Save(dst,NifSaveOptions{false,false})==0);
  NifFile got(dst);assert(got.IsValid()&&!got.HasUnknown()&&got.IsSSECompatible());
  auto* newClip=got.FindBlockByName<NiShape>(clip);auto* prevClip=src.FindBlockByName<NiShape>(clip);
  auto ca0=world(got,fixed),sw0=world(got,moving);
  assert(ca0.translation.DistanceTo(a.translation)<1e-6f&&ca0.rotation==a.rotation);
  assert(sw0.translation.DistanceTo(b.translation)<1e-6f&&sw0.rotation==b.rotation);
  assert(got.GetShapes().size()==src.GetShapes().size());
  float prior=-1e4f,after=-1e4f;const auto in=orient(Vector3(0,1,0));
  const auto inv=a.InverseTransform();
  for(auto v:verts(src,prevClip))prior=std::max(prior,inv.ApplyTransform(v).dot(in));
  for(auto v:verts(got,newClip))after=std::max(after,inv.ApplyTransform(v).dot(in));
  assert(after-prior>1.35f&&after-prior<1.85f);
  // Compare sampled surface points from the unmodified ring section
  // against the old worn clip itself, not only the procedural inputs.
  const auto oclip=verts(src,prevClip),nclip=verts(got,newClip);
  for(size_t i=0;i<sharedRing;i+=17){
   const auto ref=a.ApplyTransform(orient(prev.p[i]));
   const auto near=[&](const auto& src){return std::any_of(src.begin(),src.end(),[&](auto x){return x.DistanceTo(ref)<.0012f;});};
   assert(near(oclip)&&near(nclip));
  }
  for(auto* shape:src.GetShapes()){
   const auto name=shape->name.get();auto* now=got.FindBlockByName<NiShape>(name);assert(now);
   auto* A=src.GetShader(shape);auto* B=got.GetShader(now);
   assert(A&&B&&A->GetShaderType()==B->GetShaderType()&&A->GetBlockName()==B->GetBlockName());
   std::string t0,t1;
   for(uint32_t j=0;j<9;j++){t0.clear();t1.clear();src.GetTextureSlot(shape,t0,j);got.GetTextureSlot(now,t1,j);assert(t0==t1);}
   assert(shape->flags==now->flags);
   if(name==clip)continue;
   assert(verts(src,shape)==verts(got,now));
   assert(tris(shape)==tris(now));
   std::vector<Vector2> u,v;assert(src.GetUvsForShape(shape,u)&&got.GetUvsForShape(now,v)&&u.size()==v.size());
   for(size_t k=0;k<u.size();k++)assert(u[k]==v[k]);
   MatTransform oldBind,newBind;assert(src.GetShapeTransformSkinToBone(shape,0,oldBind)&&got.GetShapeTransformSkinToBone(now,0,newBind));
   assert(oldBind.translation.DistanceTo(newBind.translation)<1e-6f&&oldBind.rotation==newBind.rotation&&oldBind.scale==newBind.scale);
  }
  auto& h=got.GetHeader();auto* si=h.GetBlock<BSDismemberSkinInstance>(newClip->SkinInstanceRef());
  assert(si&&si->partitions.size()==1&&si->partitions[0].partID==55);
  auto* d=h.GetBlock<NiSkinData>(si->dataRef);auto* p=h.GetBlock<NiSkinPartition>(si->skinPartitionRef);
  assert(si->boneRefs.GetBlockRef(0)==got.GetBlockID(got.FindBlockByName<NiNode>(fixed)));
  assert(d->hasVertWeights&&d->bones.size()==1&&d->bones[0].vertexWeights.size()==newClip->GetNumVertices());
  assert(p->partitions.size()==1&&p->partitions[0].bones==std::vector<uint16_t>{0});
  for(auto w:p->partitions[0].vertexWeights)assert(w.w1==1.f&&w.w2==0.f&&w.w3==0.f&&w.w4==0.f);
  std::cout<<race<<"/"<<pos<<"_"<<state<<": hook-tip clearance delta "<<after-prior<<" units; all other vertices and bind poses identical\n";
 }
}
