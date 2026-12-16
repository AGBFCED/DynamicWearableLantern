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
bool keeper(std::string nm){return nm=="DWL_Test_BeltClip"||nm=="DWL_Test_FixedRing"||nm=="DWL_Test_RingBracket";}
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
void skin(NifFile& f,NiShape* s,const MatTransform& a){
 f.CreateSkinning(s);f.SetShapeBoneList(s,{swing});f.SetShapeTransformGlobalToSkin(s,MatTransform());
 f.SetShapeTransformSkinToBone(s,0,a.InverseTransform());
 auto si=f.GetHeader().GetBlock<BSDismemberSkinInstance>(s->SkinInstanceRef());assert(si&&si->partitions.size()==1);
 si->partitions[0].partID=55; std::vector<uint8_t> bon={0};std::vector<float> weight={1.f};
 for(uint16_t j=0;j<s->GetNumVertices();j++)f.SetShapeVertWeights(s->name.get(),j,bon,weight);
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
 size_t cores=0, polys=0; float highest=-1e6f, lowest=1e6f, wide=0;
 std::unordered_map<uint16_t,float> w;std::vector<std::string> bn;
 for(auto s:f.GetShapes()){
  assert(s->GetNumVertices()>0); std::vector<Triangle> tr;assert(s->GetTriangles(tr)&&!tr.empty());polys+=tr.size();
  std::vector<Vector3> ps;assert(f.GetVertsForShape(s,ps)&&ps.size()==s->GetNumVertices());
  std::vector<Vector2> uv;assert(f.GetUvsForShape(s,uv)&&uv.size()==ps.size());
  bool glow=s->name.get()==flame;bool keep=keeper(s->name.get());cores+=glow;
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
   assert(si&&!si->partitions.empty());for(auto x:si->partitions)assert(x.partID==55);
   for(size_t j=0;j<ps.size();j++)assert(w.at(j)==1.f&&b.ApplyTransform(bind.ApplyTransform(ps[j])).DistanceTo(ps[j])<.0006f);
  }else assert(s->SkinInstanceRef()->IsEmpty());
 }
 assert(cores==static_cast<size_t>(lit));
 std::cerr<<path<<" | z "<<lowest<<" "<<highest<<" w "<<wide<<std::endl;
 assert(highest>-1.5f&&lowest<-18&&lowest>-22.8f&&wide<6.8f || (!worn&&lowest>=-.01f&&highest>19&&highest<23.5&&wide<6.8f));
 std::cout<<path<<" | tri "<<polys<<" | extent z "<<lowest<<" .. "<<highest<<" | radius "<<wide<<" | light "<<cores<<'\n';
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
   const std::array<std::string,5> clipMat={"Obsidianfinishediron","Elvenelectrum","TarnishedDwemerbrass","Silverfiligree","Blackwoodandresin"};
   auto origShapes=f.GetShapes();
   for(auto s:origShapes){
    const auto nm=s->name.get();
    if(keeper(nm)){texture(f,s,texroot+clipMat[kind]+".dds");continue;}
    if(nm==flame&&lt&&!special)continue;
    f.DeleteShape(s);
   }
   if(!worn){
    float radial=0,top=0;
    for(const auto& u:AS) if(u.material!="CORE")for(const auto& q:u.p){
     radial=std::max(radial,std::hypot(q.x,q.y)*7.65f);
     top=std::max(top,q.z*7.65f);
    }
    worldCollision(f,kind,radial,top);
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
   // The custom hanger's centre is 2 scene units below the inherited fixed belt ring.
   // Mapping is identical for all three presets so live movement preserves all new art.
   constexpr float scale=7.65f;
   for(const auto& u:AS){
    const bool core=u.material=="CORE"; if(core&&!lt)continue;
    auto p=u.p,n=u.n;
    float centerZ=0; if(core){
      float lo=1e6,hi=-1e6; for(const auto& x:p){lo=std::min(lo,x.z);hi=std::max(hi,x.z);}
      centerZ=(lo+hi)*.5f;
    }
    for(auto& x:p){
     x=x*scale;
     if(worn){
      x.z-=2.45f*scale+2.f;
      if(core)x.z+=(-12.6350021f)-(centerZ*scale-2.45f*scale-2.f);
      x=place.ApplyTransform(x);
     }
    }
    if(worn)for(auto& x:n)x=place.rotation*x;
    auto label=core?std::string(flame):"DWL_"+race+"_"+u.material;
    auto s=f.CreateShapeFromData(label,&p,&u.t,&u.uv,&n);assert(s&&s->GetNumVertices()==p.size());
    auto m=dynamic_cast<BSLightingShaderProperty*>(f.GetShader(s));assert(m);
    // Match the game's ordinary opaque iron shader. No particle systems or injected controllers.
    m->shaderFlags1=2181038851u;m->shaderFlags2=32769u;
    m->shaderFlags1&=~(SLSF1_SKINNED|SLSF1_VERTEX_ALPHA);
    m->shaderFlags2&=~SLSF2_VERTEX_COLORS;
    m->glossiness=std::max(8.f,56.f*(1.f-u.rough));
    m->specularStrength=.20f+u.metal*.66f;
    m->specularColor=Vector3(.77f,.74f,.70f);
    texture(f,s,texroot+(core?(kind==2?"CoreTeal":"CoreBlue"):u.material)+".dds");
    std::string normal="textures\\DWL\\flat_n.dds";f.SetTextureSlot(s,normal,1);
    s->flags=0;
    if(core){
     m->shaderFlags1|=SLSF1_OWN_EMIT;
     m->emissiveColor=kind==2?Vector3(.31f,.95f,.73f):Vector3(.52f,.73f,1.f);
     m->emissiveMultiple=1.5f;s->flags|=1;
     auto q=s->GetBounds();float radius=0;
     q.center=expected;for(const auto& a:p)radius=std::max(radius,a.DistanceTo(expected));
     q.radius=radius;s->SetBounds(q);
    }
    if(worn){skin(f,s,place);m->shaderFlags1|=SLSF1_SKINNED;}
   }
   auto path=dir/(pos+"_"+state+".nif");
   f.DeleteUnreferencedBlocks<NiObject>();assert(f.Save(path,NifSaveOptions{false,false})==0);
   NifFile ret(path);check(ret,race+"/"+path.filename().string(),worn,lt,kind,place,expected);
  }
 }
}
