#include "NifFile.hpp"
#include "bhk.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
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
void check(NifFile& f,std::string path,bool worn,bool lit,int kind,const MatTransform& a,Vector3 expected){
 assert(f.IsValid()&&f.IsSSECompatible()&&!f.HasUnknown());
 assert(worn==(f.FindBlockByName<NiStringExtraData>("HDT Skinned Mesh Physics Object")!=nullptr));
 if(worn){assert(world(f,swing).translation.DistanceTo(a.translation)<1e-4f);assert(world(f,swing).rotation==a.rotation);}
 assert(f.GetRootNode()->collisionRef.IsEmpty()==worn);
 if(!worn){
  auto& h=f.GetHeader();auto* co=h.GetBlock<bhkCollisionObject>(f.GetRootNode()->collisionRef.index);assert(co&&co->targetRef.index==f.GetBlockID(f.GetRootNode()));
  auto* b=h.GetBlock<bhkRigidBody>(co->bodyRef.index);assert(b&&b->mass>0);
  auto* hull=h.GetBlock<bhkConvexVerticesShape>(b->shapeRef.index);assert(hull&&hull->verts.size()==16&&hull->normals.size()==10);
  for(auto v:hull->verts)for(auto n:hull->normals)assert(v.x*n.x+v.y*n.y+v.z*n.z+n.w<.00001f);
 }
 size_t cores=0, polys=0;
 auto* eyeShape=f.FindBlockByName<NiShape>(eye);
 auto* clipShape=f.FindBlockByName<NiShape>("DWL_Test_BeltClip");
 assert(eyeShape && bool(clipShape)==worn);
 assert(!f.FindBlockByName<NiShape>("DWL_Test_FixedRing")&&!f.FindBlockByName<NiShape>("DWL_Test_RingBracket"));
 if(worn)assert(world(f,anchor).translation.DistanceTo(world(f,swing).translation)<2e-4f);
 float highest=-1e6f, lowest=1e6f, wide=0;
 std::unordered_map<uint16_t,float> w;std::vector<std::string> bn;
 for(auto s:f.GetShapes()){
  assert(s->GetNumVertices()>0); std::vector<Triangle> tr;assert(s->GetTriangles(tr)&&!tr.empty());polys+=tr.size();
  std::vector<Vector3> ps;assert(f.GetVertsForShape(s,ps)&&ps.size()==s->GetNumVertices());
  std::vector<Vector2> uv;assert(f.GetUvsForShape(s,uv)&&uv.size()==ps.size());
  bool glow=s->name.get()==flame;bool keep=keeper(s->name.get());cores+=glow;
  if(!glow){
   auto* m=dynamic_cast<BSLightingShaderProperty*>(f.GetShader(s));assert(m&&m->alpha==1.f&&!f.GetAlphaProperty(s));
   assert(m->shaderFlags2&SLSF2_ZBUFFER_WRITE);
   assert(m->controllerRef.IsEmpty());
   std::string n;f.GetTextureSlot(s,n,1);assert(n.find("_n.dds")!=n.npos);
   assert(s->HasNormals()&&s->HasTangents());
  }
  if(glow){
   assert(s->flags&1); assert(s->GetBounds().center.DistanceTo(expected)<.65f);
   auto* sh=f.GetShader(s);assert(sh);
   if(kind==2||kind==3){
    auto* l=dynamic_cast<BSLightingShaderProperty*>(sh);assert(l&&l->shaderFlags1&SLSF1_OWN_EMIT);assert(sh->controllerRef.IsEmpty());
   }else{
    auto* q=dynamic_cast<BSEffectShaderProperty*>(sh);assert(q&&!q->controllerRef.IsEmpty());
   }
  }
  if(!glow&&!keep)for(auto v:ps){
   const auto p=worn?a.InverseTransform().ApplyTransform(v):v;
   assert(std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z));
   highest=std::max(highest,p.z);lowest=std::min(lowest,p.z);wide=std::max(wide,std::hypot(p.x,p.y));
  }
  if(worn){
   assert(f.GetShapeBoneList(s,bn)==1&&bn[0]==(keep?anchor:swing));
   MatTransform bind;assert(f.GetShapeTransformSkinToBone(s,0,bind));const auto b=world(f,bn[0].c_str());
   assert(f.GetShapeBoneWeights(s,0,w)==ps.size());
   auto si=f.GetHeader().GetBlock<BSDismemberSkinInstance>(s->SkinInstanceRef());
   assert(si&&si->partitions.size()==1&&si->partitions[0].partID==55&&si->partitions[0].flags==257);
   assert(si->targetRef.index==f.GetBlockID(f.GetRootNode()));
   assert(si->boneRefs.GetSize()==1);
   auto& hdr=f.GetHeader();
   auto* data=hdr.GetBlock<NiSkinData>(si->dataRef);
   auto* part=hdr.GetBlock<NiSkinPartition>(si->skinPartitionRef);
   assert(data&&data->hasVertWeights&&data->numBones==1&&data->bones.size()==1);
   auto& cpu=data->bones[0];
   assert(cpu.numVertices==ps.size()&&cpu.vertexWeights.size()==ps.size());
   assert(part&&part->partitions.size()==1&&part->vertData.size()==ps.size());
   auto& block=part->partitions[0];
   assert(block.numBones==1&&block.bones.size()==1&&block.bones[0]==0);
   assert(block.numTriangles==tr.size()&&block.hasVertexMap&&block.hasBoneIndices&&block.hasVertexWeights);
   assert(block.numWeightsPerVertex==4&&block.numVertices==ps.size());
   std::vector<bool> was(ps.size());for(auto sw:cpu.vertexWeights){assert(sw.index<ps.size()&&!was[sw.index]&&sw.weight==1.f);was[sw.index]=true;}
   auto* realBone=hdr.GetBlock<NiNode>(si->boneRefs.GetBlockRef(0));assert(realBone&&realBone->name.get()==bn[0]);
   auto* pelvis=f.GetParentNode(realBone);assert(pelvis&&pelvis->name.get()=="NPC Pelvis [Pelv]");
   const Vector3 waist(14.f,-6.f,5.f),hand(-30.f,10.f,22.f);
   auto waistMoved=b;waistMoved.translation=waistMoved.translation+waist;
   for(size_t j=0;j<ps.size();j++){
    const auto& gpu=part->vertData[j];
    assert(was[j]&&w.at(j)==1.f&&gpu.weightBones[0]==0&&gpu.weights[0]==1.f);
    assert(gpu.weights[1]==0.f&&gpu.weights[2]==0.f&&gpu.weights[3]==0.f);
    auto pw=block.vertexWeights[j];
    assert(block.vertexMap[j]==j&&block.boneIndices[j].i1==0&&pw.w1==1.f&&pw.w2==0&&pw.w3==0&&pw.w4==0);
    const auto moved=waistMoved.ApplyTransform(bind.ApplyTransform(ps[j]));
    assert(b.ApplyTransform(bind.ApplyTransform(ps[j])).DistanceTo(ps[j])<.0006f);
    assert(moved.DistanceTo(ps[j]+waist)<.0006f&&moved.DistanceTo(ps[j]+hand)>4.f);
   }
  }else assert(s->SkinInstanceRef()->IsEmpty());
 }
 assert(cores==static_cast<size_t>(lit));
 std::cerr<<path<<" | z "<<lowest<<" "<<highest<<" w "<<wide<<std::endl;
 assert(highest>-1.5f&&lowest<-18&&lowest>-22.8f&&wide<6.8f || (!worn&&lowest>=-.01f&&highest>19&&highest<23.5&&wide<6.8f));
 std::cout<<path<<" | tri "<<polys<<" | extent z "<<lowest<<" .. "<<highest<<" | radius "<<wide<<" | light "<<cores<<'\n';
}
void repairLegacy(const fs::path& base,const fs::path& out,bool nordic){
 const auto clip=nordic?"DWL_Nordic_BeltClip":"DWL_Test_BeltClip";
 const auto fixed=nordic?"DWL_Nordic_SMP_Anchor":anchor,moving=nordic?"DWL_Nordic_SMP_Swing":swing;
 const auto body=nordic?"DWL_Nordic_Body":"DWL_Test_Roof";
 const auto fx=nordic?"DWL_Nordic_EmbeddedFlame056":flame;
 const auto dark="Obsidianfinishediron";
 for(const auto& pos:W)for(const auto& status:{"OFF","ON"}){
  const auto posState=std::string(pos)+"_"+status;
  const auto name=nordic?posState+".nif":"DWL_Lantern_"+posState+(posState=="BackRight_ON"?"_MaterialTest":"")+".nif";
  const auto folder=nordic?"meshes/DWL/Nordic":"meshes/DWL";
  const auto source=base/folder/name;NifFile f(source);
  auto* donor=f.FindBlockByName<NiShape>(body);auto* old=f.FindBlockByName<NiShape>(clip);
  assert(donor&&old&&!f.GetAlphaProperty(donor));
  const auto F=world(f,fixed),S=world(f,moving);
  assert(F.translation.DistanceTo(S.translation)<1e-4f);
  const auto inward=F.InverseTransform().ApplyTransform(old->GetBounds().center);
  const auto angle=std::atan2(inward.y,inward.x)-1.5707963267949f;
  const float ca=std::cos(angle),sa=std::sin(angle);
  auto orient=[&](Vector3 x){return Vector3(ca*x.x-sa*x.y,sa*x.x+ca*x.y,x.z);};
  std::vector<Vector3> roof;assert(f.GetVertsForShape(donor,roof));
  float z=-1e6;const auto inv=S.InverseTransform();
  for(auto v:roof)z=std::max(z,inv.ApplyTransform(v).z);
  assert(nordic?(z>-5.4f&&z<-5.0f):(z>-4.2f&&z<-3.9f));
  const auto removed=nordic?std::vector<std::string>{clip,"DWL_Nordic_RingBracket","DWL_Nordic_FixedRing","DWL_Nordic_Handle"}:
    std::vector<std::string>{clip,"DWL_Test_RingBracket","DWL_Test_FixedRing","DWL_Test_Hanger","DWL_Test_MovingEye"};
  for(const auto& nm:removed){
   auto p=f.FindBlockByName<NiShape>(nm);assert(p);f.DeleteShape(p);
  }
  auto hinge=fittedEyeAt(dark,z,nordic?1.52f:1.42f);
  auto mount=fittedClip(0,Vector3(0,1,0));
  for(bool isFixed:{true,false}){
   const auto& target=isFixed?F:S;
   const auto& u=isFixed?mount:hinge;
   auto p=u.p,n=u.n;
   for(auto& v:p)v=target.ApplyTransform(orient(v));
   for(auto& v:n)v=target.rotation*orient(v);
   auto* g=dynamic_cast<BSTriShape*>(f.CloneShape(donor,isFixed?clip:eye));
   assert(g&&!f.GetAlphaProperty(g));
   auto ver=f.GetHeader().GetVersion();
   g->Create(ver,&p,&u.t,&u.uv,&n);
   auto* sh=dynamic_cast<BSLightingShaderProperty*>(f.GetShader(g));
   assert(sh&&sh->alpha==1&&(sh->shaderFlags2&SLSF2_ZBUFFER_WRITE));
   sh->glossiness=31;sh->specularStrength=.70f;sh->specularColor=Vector3(.72f,.74f,.76f);
   texture(f,g,texroot+std::string(dark)+".dds");
   std::string norm=texroot+std::string(dark)+"_n.dds";f.SetTextureSlot(g,norm,1);
   skin(f,g,target,isFixed,fixed,moving);
  }
  const auto dest=out/folder/name;fs::create_directories(dest.parent_path());
  f.DeleteUnreferencedBlocks<NiObject>();assert(f.Save(dest,NifSaveOptions{false,false})==0);
  NifFile ret(dest),src(source);assert(ret.IsSSECompatible()&&ret.IsValid()&&!ret.HasUnknown());
  assert(ret.FindBlockByName<NiStringExtraData>("HDT Skinned Mesh Physics Object")->stringData.get()==src.FindBlockByName<NiStringExtraData>("HDT Skinned Mesh Physics Object")->stringData.get());
  for(auto* s:src.GetShapes()){
   const auto nm=s->name.get();
   if(std::find(removed.begin(),removed.end(),nm)!=removed.end())continue;
   auto* t=ret.FindBlockByName<NiShape>(nm);assert(t);
   std::vector<Vector3> a,b;std::vector<Vector2> uv,vv;
   assert(src.GetVertsForShape(s,a)&&ret.GetVertsForShape(t,b)&&a==b);
   assert(src.GetUvsForShape(s,uv)&&ret.GetUvsForShape(t,vv)&&uv.size()==vv.size());for(size_t i=0;i<uv.size();i++)assert(uv[i]==vv[i]);
   assert(s->flags==t->flags&&s->GetBounds().center.DistanceTo(t->GetBounds().center)<1e-5f);
  }
  for(auto* nm:{clip,eye}){
   auto* g=ret.FindBlockByName<NiShape>(nm);assert(g);
   std::vector<std::string> bone;assert(ret.GetShapeBoneList(g,bone)==1&&bone[0]==(nm==clip?fixed:moving));
   auto& h=ret.GetHeader();auto* si=h.GetBlock<BSDismemberSkinInstance>(g->SkinInstanceRef());
   assert(si&&si->partitions.size()==1&&si->partitions[0].partID==55);
   auto* d=h.GetBlock<NiSkinData>(si->dataRef);
   auto* p=h.GetBlock<NiSkinPartition>(si->skinPartitionRef);
   assert(d&&d->hasVertWeights&&d->bones.size()==1&&d->bones[0].vertexWeights.size()==g->GetNumVertices());
   assert(p&&p->partitions.size()==1&&p->partitions[0].bones==std::vector<uint16_t>{0});
   for(auto w:p->partitions[0].vertexWeights)assert(w.w1==1.f&&w.w2==0.f&&w.w3==0.f&&w.w4==0.f);
  }
  std::cout<<(nordic?"Nordic/":"Iron/")<<name<<" | keyring bail seat "<<z<<" | original body, flame, pivots and slot 55 preserved\n";
 }
}
int main(int argc,char** argv){
 assert(argc==4);fs::path base=argv[1],art=argv[2],out=argv[3];
 for(int kind=0;kind<5;kind++){
  std::string race=R[kind];auto AS=load(art/(race+".dwlgeo"));
  auto dir=out/"meshes/DWL"/race;fs::create_directories(dir);
  for(int variant=0;variant<7;variant++){
   const bool worn=variant<6,lt=worn&&variant%2;const std::string pos=worn?W[variant/2]:"World";
   const bool special=kind==2||kind==3;
   const std::string state=lt?"ON":"OFF";
   const auto stem=worn? "DWL_Lantern_"+pos+"_"+state+(variant==1?"_MaterialTest":""):"Nordic/World_OFF";
   NifFile f(base/"meshes/DWL"/(stem+".nif"));assert(f.IsValid());
   
   MatTransform place=worn?world(f,swing):MatTransform();
   auto* fl=f.FindBlockByName<NiShape>(flame);
   auto expected=place.ApplyTransform(Vector3(0,0,-12.6350021f));
   if(lt){assert(fl);expected=fl->GetBounds().center;}
   auto origShapes=f.GetShapes();
   auto* donor=worn?f.FindBlockByName<NiShape>("DWL_Test_CageBar0"):origShapes.at(0);
   assert(donor&&!f.GetAlphaProperty(donor)&&dynamic_cast<BSLightingShaderProperty*>(f.GetShader(donor)));
   MatTransform fixedPlace=worn?world(f,anchor):MatTransform();
   float hardwareYaw=0.f;
   if(worn){
    auto* oldClip=f.FindBlockByName<NiShape>("DWL_Test_BeltClip");
    const auto inward=fixedPlace.InverseTransform().ApplyTransform(oldClip->GetBounds().center);
    hardwareYaw=std::atan2(inward.y,inward.x)-1.5707963267949f;
   }
   for(auto s:origShapes){
    const auto nm=s->name.get();
    if(s==donor)continue;

    if(nm==flame&&lt&&!special)continue;
    f.DeleteShape(s);
   }
   if(!worn){
    float radial=0,top=0;
    for(const auto& u:AS) if(u.material!="CORE")for(const auto& q:u.p){
     radial=std::max(radial,std::hypot(q.x,q.y)*7.65f);
     top=std::max(top,q.z*7.65f);
    }
    worldCollision(f,kind,radial,std::max(top,artOrigin+EyeZ+EyeR+EyeWire));
   }
   if(lt&&!special){
    auto* f0=f.FindBlockByName<NiShape>(flame);assert(f0);
    std::vector<Vector3> vv;assert(f.GetVertsForShape(f0,vv));
    for(auto& v:vv)v=expected+(v-expected)*.79f;
    f.SetVertsForShape(f0,vv);
    auto fBound=f0->GetBounds();fBound.center=expected;fBound.radius*=.79f;f0->SetBounds(fBound);
    auto* m=dynamic_cast<BSEffectShaderProperty*>(f.GetShader(f0));assert(m);
    if(kind==0){m->baseColor.g*=.72f;m->baseColor.b*=.54f;}
    if(kind==4){m->baseColor.r*=.69f;m->baseColor.b*=.45f;}
    auto bn=fBound;bn.center=place.InverseTransform().ApplyTransform(bn.center);assert(f.SetShapeBoneBounds(flame,0,bn));
   }
   const float ca=std::cos(hardwareYaw),sa=std::sin(hardwareYaw);
   auto orient=[&](Vector3 x){return Vector3(ca*x.x-sa*x.y,sa*x.x+ca*x.y,x.z);};
   auto working=AS;
   working.push_back(fittedEye(kind));
   const size_t eyeIndex=working.size()-1;
   if(worn)working.push_back(fittedClip(kind,Vector3(0,1,0)));
   for(size_t i=0;i<working.size();++i){
    const auto& u=working[i];
    const bool core=u.material=="CORE"; if(core&&!lt)continue;
    const bool clip=i>eyeIndex,hardware=i>=eyeIndex;
    const auto& target=clip?fixedPlace:place;
    auto p=u.p,n=u.n;
    float centerZ=0; if(core){
     float lo=1e6,hi=-1e6; for(const auto& x:p){lo=std::min(lo,x.z);hi=std::max(hi,x.z);}
     centerZ=(lo+hi)*.5f;
    }
    for(auto& x:p){
     if(hardware){
      x=orient(x);
      if(!worn)x.z+=artOrigin;
     }else{
      x=x*shapeScale;
      if(worn){
       x.z-=artOrigin;
       if(core)x.z+=(-12.6350021f)-(centerZ*shapeScale-artOrigin);
      }
     }
     if(worn)x=target.ApplyTransform(x);
    }
    for(auto& x:n){
     if(hardware)x=orient(x);
     if(worn)x=target.rotation*x;
    }
    auto label=core?std::string(flame):clip?"DWL_Test_BeltClip":hardware?eye:"DWL_"+race+"_"+u.material;
    // Clone the working material *and* geometry/skin containers. Replace
    // only the surface and vertex payload; no glass blend or guessed flags.
    auto s=dynamic_cast<BSTriShape*>(f.CloneShape(donor,label));
    assert(s&&!f.GetAlphaProperty(s));
    auto ver=f.GetHeader().GetVersion();
    s->Create(ver,&p,&u.t,&u.uv,&n);
    assert(s->GetNumVertices()==p.size());
    auto m=dynamic_cast<BSLightingShaderProperty*>(f.GetShader(s));assert(m&&m->alpha==1.f);
    assert(m->shaderFlags2&SLSF2_ZBUFFER_WRITE);
    if(worn)assert(m->shaderFlags1&SLSF1_SKINNED);
    m->glossiness=std::max(12.f,61.f*(1.f-u.rough));
    m->specularStrength=.16f+u.metal*.72f;
    if(u.material.find("enamel")!=std::string::npos){m->glossiness=48.f;m->specularStrength=.50f;}
    if(u.material=="Blackwoodandresin"||u.material=="Reedfiber"){m->glossiness=16.f;m->specularStrength=.18f;}
    m->specularColor=Vector3(.82f,.80f,.77f);
#include "material_table.inc"
    texture(f,s,texroot+(core?(kind==2?"CoreTeal":"CoreBlue"):u.material)+".dds");
    std::string normal=core?"textures\\DWL\\flat_n.dds":texroot+u.material+"_n.dds";
    // Use per-material normal where present; the smooth emissive cores and
    // minor decoration use the proven base flat normal.
    if(!core&&!fs::exists(out/"textures/DWL/Racial"/(u.material+"_n.dds")))normal="textures\\DWL\\flat_n.dds";
    f.SetTextureSlot(s,normal,1);
    if(core){
     m->shaderFlags1|=SLSF1_OWN_EMIT;
     m->emissiveColor=kind==2?Vector3(.31f,.95f,.73f):Vector3(.52f,.73f,1.f);
     m->emissiveMultiple=1.5f;s->flags|=1;
     auto q=s->GetBounds();float radius=0;
     q.center=expected;for(const auto& a:p)radius=std::max(radius,a.DistanceTo(expected));
     q.radius=radius;s->SetBounds(q);
    }
    if(worn){skin(f,s,target,clip);m->shaderFlags1|=SLSF1_SKINNED;}
   }
   f.DeleteShape(donor);
   auto path=dir/(pos+"_"+state+".nif");
   f.DeleteUnreferencedBlocks<NiObject>();assert(f.Save(path,NifSaveOptions{false,false})==0);
   NifFile ret(path);check(ret,race+"/"+path.filename().string(),worn,lt,kind,place,expected);
  }
 }
 repairLegacy(base,out,true);
 repairLegacy(base,out,false);
}
