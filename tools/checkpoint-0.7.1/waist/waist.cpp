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

Art keepTris(NifFile& n,BSTriShape* shape,size_t lo,size_t hi){
 auto pos=verts(n,shape),nor=*n.GetNormalsForShape(shape); std::vector<Vector2> u;
 assert(n.GetUvsForShape(shape,u)&&u.size()==pos.size()&&nor.size()==pos.size());
 auto ts=tris(shape); assert(lo<hi&&hi<=ts.size());
 Art out;std::map<uint16_t,uint16_t> used;
 auto add=[&](uint16_t idx){
  auto [it,fresh]=used.emplace(idx,out.p.size());assert(idx<pos.size());
  if(fresh){out.p.push_back(pos[idx]);out.n.push_back(nor[idx]);out.uv.push_back(u[idx]);}
  return it->second;
 };
 for(size_t j=lo;j<hi;j++){
  const auto t=ts[j];auto x=add(t.p1),y=add(t.p2),z=add(t.p3);
  out.t.emplace_back(x,y,z);
 }
 return out;
}
void append(Art& a,const Art& b){
 const size_t n=a.p.size();assert(n+b.p.size()<65535);
 a.p.insert(a.p.end(),b.p.begin(),b.p.end());a.n.insert(a.n.end(),b.n.begin(),b.n.end());a.uv.insert(a.uv.end(),b.uv.begin(),b.uv.end());
 for(auto t:b.t)a.t.emplace_back(n+t.p1,n+t.p2,n+t.p3);
}
void sameTransform(const MatTransform& x,const MatTransform& y){assert(x.translation==y.translation&&x.rotation==y.rotation&&x.scale==y.scale);}
void put(NifFile& n,BSTriShape* g,const Art& ar,const MatTransform& frame,bool fixed,const char* a,const char* b){
 auto ver=n.GetHeader().GetVersion();g->Create(ver,&ar.p,&ar.t,&ar.uv,&ar.n);skin(n,g,frame,fixed,a,b);
}
int main(int ac,char**argv){
 assert(ac==3);const fs::path base=argv[1],out=argv[2];
 // 0.7.0's fixtures: fixed loop, split overlap including caps, then the
 // inward hook; moving eye, drop loop, then the original roof collar.
 constexpr size_t fixedRingTris=(56+23)*10*2+20,movingRingTris=(44+48)*10*2,collarTris=12*3*2;
 const Art full=fittedClip(0,Vector3(0,1,0),true,true,true);
 const Art prev=fittedClip(0,Vector3(0,1,0),true,true);
 assert(full.t.size()>fixedRingTris&&prev.t.size()>fixedRingTris);
 for(std::string race:fam)for(int i=0;i<6;i++){
  const bool nord=race=="Nordic",imperial=race=="Imperial",lit=i%2;
  const std::string state=lit?"ON":"OFF",pos=W[i/2];
  const std::string ironFn="DWL_Lantern_"+pos+"_"+state+(i==1?"_MaterialTest":"")+".nif";
  const std::string rel=imperial?ironFn:race+"/"+pos+"_"+state+".nif";
  const std::string fixed=nord?"DWL_Nordic_SMP_Anchor":anchor,moving=nord?"DWL_Nordic_SMP_Swing":swing;
  const std::string clip=nord?"DWL_Nordic_BeltClip":"DWL_Test_BeltClip";
  NifFile n(base/"meshes/DWL"/rel),src(base/"meshes/DWL"/rel);
  assert(n.IsValid()&&n.IsSSECompatible()&&!n.HasUnknown()&&src.IsValid());
  auto* g=n.FindBlockByName<BSTriShape>(clip);
  auto* e=n.FindBlockByName<BSTriShape>(nord?"DWL_NordSquare_Keyring":imperial?"DWL_ImperialPatrol_Keyring":eye);
  assert(g&&e&&!n.GetAlphaProperty(g)&&!n.GetAlphaProperty(e));
  const auto a=world(n,fixed.c_str()),s=world(n,moving.c_str());
  assert(a.translation.DistanceTo(s.translation)<1e-4f&&a.rotation==s.rotation);
  const auto oldHook=verts(n,g);
  const auto p0=a.InverseTransform().ApplyTransform(oldHook[0]);
  assert(std::abs(std::hypot(p0.x,p0.y)-.846f)<.002f);
  const float yaw=std::atan2(p0.y,p0.x),c=std::cos(yaw),sn=std::sin(yaw);
  auto orient=[&](Vector3 p){return Vector3(c*p.x-sn*p.y,sn*p.x+c*p.y,p.z);};
  const auto originalFixed=tris(g);
  assert(originalFixed.size()==full.t.size()&&tris(e).size()==movingRingTris+collarTris);
  auto hook=keepTris(n,g,fixedRingTris,originalFixed.size());
  auto collar=keepTris(n,e,movingRingTris,movingRingTris+collarTris);
  // Check the retained triangles against the known exact 0.7.0 fixture.
  auto checkHook=[&](const auto& v,const auto& t){
   for(size_t k=0;k<t.size();++k){
    const auto gold=full.t[fixedRingTris+k],got=t[k];
    for(auto id:{gold.p1,gold.p2,gold.p3}){
     const auto target=a.ApplyTransform(orient(full.p[id]));
     assert(target.DistanceTo(v[got.p1])<.0012f||target.DistanceTo(v[got.p2])<.0012f||target.DistanceTo(v[got.p3])<.0012f);
    }
   }
  };
  checkHook(hook.p,hook.t);
  Vector3 roof(0,0,0);for(auto p:collar.p)roof+=p;roof/=float(collar.p.size());
  float cr=0;for(auto p:collar.p)cr=std::max(cr,p.DistanceTo(roof));assert(cr>.2f&&cr<1.1f);
  const auto joint=a.ApplyTransform(Vector3(0,0,HookFit::rootHeight));
  const auto along=a.rotation*orient(Vector3(1,0,0)),toward=a.rotation*orient(Vector3(0,1,0));
  const float rise=joint.DistanceTo(roof);
  assert(rise>2.5f&&rise<9.5f&&joint.z>roof.z+2.5f);
  // Dense solid hanger rather than an open eye. Its narrow tapered stem
  // bows toward the waist and stops at the intact hook's inner root.
  const std::vector<Vector3> path={roof,(roof*.8f+joint*.2f)+toward*.27f,
    (roof*.45f+joint*.55f)+toward*.39f,(roof*.16f+joint*.84f)+toward*.20f,joint+toward*.11f};
  Art cap;tube(cap,path,.255f,false,along);
  if(nord)for(auto& x:cap.uv){x.u=.063f+.17f*std::clamp(x.u,0.f,1.f);x.v=.07f+.17f*std::clamp(x.v,0.f,1.f);}
  // A conservative angular envelope (.075, .075, .025) moves the swing
  // socket by < .18 units at the hook root, within the .255+.22 overlap.
  const float bound=(joint+toward*.11f).DistanceTo(s.translation)*std::sqrt(.075f*.075f*2.f+.025f*.025f);
  assert(bound+.11f<.31f);
  const auto ringName=e->name.get();
  append(collar,cap);weld(collar);
  put(n,g,hook,a,true,fixed.c_str(),moving.c_str());
  put(n,e,collar,s,false,fixed.c_str(),moving.c_str());
  auto dst=out/"meshes/DWL"/rel;fs::create_directories(dst.parent_path());
  assert(n.Save(dst,NifSaveOptions{false,false})==0);
  NifFile got(dst);assert(got.IsValid()&&!got.HasUnknown()&&got.IsSSECompatible());
  sameTransform(world(got,fixed.c_str()),a);sameTransform(world(got,moving.c_str()),s);
  auto* fixedG=got.FindBlockByName<NiShape>(clip);
  checkHook(verts(got,fixedG),tris(fixedG));
  assert(got.GetShapes().size()==src.GetShapes().size());
  const auto xml=[](NifFile& m){
   auto e=m.FindBlockByName<NiStringExtraData>("HDT Skinned Mesh Physics Object");
   assert(e);return e->stringData.get();
  };
  assert(xml(got)==xml(src));
  int flames=0;
  for(auto* shape:src.GetShapes()){
   const auto nm=shape->name.get();auto* now=got.FindBlockByName<BSTriShape>(nm);assert(now&&shape->flags==now->flags);
   std::string t0,t1;
   for(uint32_t j=0;j<9;j++){t0.clear();t1.clear();src.GetTextureSlot(shape,t0,j);got.GetTextureSlot(now,t1,j);assert(t0==t1);}
   auto* m0=src.GetShader(shape);auto* m1=got.GetShader(now);
   assert(m0&&m1&&m0->GetShaderType()==m1->GetShaderType()&&std::string(m0->GetBlockName())==m1->GetBlockName());
   MatTransform b0,b1;assert(src.GetShapeTransformSkinToBone(shape,0,b0)&&got.GetShapeTransformSkinToBone(now,0,b1));
   sameTransform(b0,b1);
   auto& h=got.GetHeader();auto* si=h.GetBlock<BSDismemberSkinInstance>(now->SkinInstanceRef());
   assert(si&&si->partitions.size()==1&&si->partitions[0].partID==55);
   assert(si->boneRefs.GetBlockRef(0)==got.GetBlockID(got.FindBlockByName<NiNode>(nm==clip?fixed:moving)));
   auto* d=h.GetBlock<NiSkinData>(si->dataRef);auto* p=h.GetBlock<NiSkinPartition>(si->skinPartitionRef);
   assert(d&&p&&d->hasVertWeights&&d->bones.size()==1&&d->bones[0].vertexWeights.size()==now->GetNumVertices());
   assert(p->partitions.size()==1&&p->partitions[0].bones==std::vector<uint16_t>{0});
   for(auto w:p->partitions[0].vertexWeights)assert(w.w1==1.f&&w.w2==0.f&&w.w3==0.f&&w.w4==0.f);
   for(auto& v:now->vertData)assert(v.weights[0]==1.f&&v.weights[1]==0.f&&v.weightBones[0]==0);
   if(nm==clip||nm==ringName)continue;
   flames+=nm.find("_EmbeddedFlame056")!=std::string::npos;
   assert(verts(src,shape)==verts(got,now)&&tris(shape)==tris(now));
   assert(shape->GetBounds().center==now->GetBounds().center&&shape->GetBounds().radius==now->GetBounds().radius);
   std::vector<Vector2> uv0,uv1;assert(src.GetUvsForShape(shape,uv0)&&got.GetUvsForShape(now,uv1)&&uv0.size()==uv1.size());
   for(size_t k=0;k<uv0.size();k++)assert(uv0[k]==uv1[k]);
  }
  assert(flames==int(lit));
  std::cout<<race<<"/"<<pos<<"_"<<state<<": exact original inward hook, rings removed, closed hanger seated on collar, body/flame/bind/slot/SMP unchanged\n";
 }
}
