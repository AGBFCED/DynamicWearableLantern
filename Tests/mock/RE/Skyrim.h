#pragma once
#include <array>
#include <string>
#include <vector>
#include <utility>
namespace RE{
struct NiNode;struct BSGeometry;
struct NiPoint3{float x{},y{},z{};};
struct Matrix{
 float entry[3][3]={{1,0,0},{0,1,0},{0,0,1}};
 Matrix Transpose()const{Matrix m;for(int i=0;i<3;++i)for(int j=0;j<3;++j)m.entry[i][j]=entry[j][i];return m;}
 Matrix operator*(const Matrix& o)const{Matrix m;for(int i=0;i<3;++i)for(int j=0;j<3;++j){float x=0;for(int k=0;k<3;++k)x+=entry[i][k]*o.entry[k][j];m.entry[i][j]=x;}return m;}
};
using NiMatrix3=Matrix;
inline NiPoint3 operator-(NiPoint3 a,NiPoint3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
struct NiTransform{
 NiPoint3 translate{};float scale{1};Matrix rotate{};
 NiPoint3 operator*(const NiPoint3& p)const{
  const auto row=[&](int i){return scale*(rotate.entry[i][0]*p.x+rotate.entry[i][1]*p.y+rotate.entry[i][2]*p.z);};
  return {translate.x+row(0),translate.y+row(1),translate.z+row(2)};
 }
 NiTransform Invert()const{
  NiTransform inv{{},1/scale,rotate.Transpose()};
  inv.translate=inv*NiPoint3{-translate.x,-translate.y,-translate.z};
  return inv;
 }
 NiTransform operator*(const NiTransform& o)const{return {(*this)*o.translate,scale*o.scale,rotate*o.rotate};}
};
struct NiUpdateData{};
struct BSFixedString{
 std::string a;BSFixedString(const char* p=""):a(p){} const char* c_str()const{return a.c_str();}
};
template<class T>class NiPointer{
 T* obj=nullptr;
public:
 NiPointer()=default;explicit NiPointer(T* p):obj(p){} T* get()const{return obj;}
 T* operator->()const{return obj;} explicit operator bool()const{return obj!=nullptr;}
 void reset(T* p=nullptr){obj=p;}
};
struct NiObject{
 virtual ~NiObject()=default;
 virtual NiNode* AsNode(){return nullptr;}
 virtual BSGeometry* AsGeometry(){return nullptr;}
 virtual void CreateDeepCopy(NiPointer<NiObject>& o){o.reset();}
};
struct NiAVObject:NiObject{
 BSFixedString name;NiNode* parent=nullptr;NiTransform local,world;
 struct Bound{NiPoint3 center{};float radius{1};} worldBound;
 float fadeAmount=1.f;
 bool culled=false,badUpdate=false;
 bool GetAppCulled()const{return culled;} void SetAppCulled(bool v){culled=v;}
 virtual NiAVObject* GetObjectByName(const BSFixedString& n){return name.a==n.a?this:nullptr;}
 virtual void Update(NiUpdateData&);
};
struct NiNode:NiAVObject{
 std::vector<NiPointer<NiAVObject>> kids;
 bool denyAttach=false,deepAlias=false;
 NiNode* AsNode()override{return this;}
 auto& GetChildren(){return kids;}
 void AttachChild(NiAVObject* o,bool){if(denyAttach)return;kids.emplace_back(o);o->parent=this;}
 void DetachChild(NiAVObject* o){for(auto it=kids.begin();it!=kids.end();++it)if(it->get()==o){kids.erase(it);o->parent=nullptr;return;}}
 NiAVObject* GetObjectByName(const BSFixedString& n)override{if(auto* v=NiAVObject::GetObjectByName(n))return v;for(auto c:kids)if(auto* v=c->GetObjectByName(n))return v;return nullptr;}
 void Update(NiUpdateData& d)override{NiAVObject::Update(d);for(auto c:kids)c->Update(d);}

};
inline void NiAVObject::Update(NiUpdateData&){world=parent?parent->world*local:local;worldBound.center=world.translate;worldBound.radius=badUpdate?0.f:1.f;}
struct SkinData{unsigned bones=1;};
struct SkinInstance{
 NiAVObject** bones=nullptr;SkinData* skinData=nullptr;
 void* skinPartition=nullptr;const NiTransform** boneWorldTransforms=nullptr;NiAVObject* rootParent=nullptr;
 void* boneMatrices=nullptr;void* prevBoneMatrices=nullptr;void* skinToWorldWorldToSkinMatrix=nullptr;
};
using NiSkinInstance=SkinInstance;
struct NiProperty:NiObject{};
struct BSLightingShaderProperty:NiProperty{
 int refs=1; float alpha=.3f,opacity=.4f;
 void* material=this;
 int GetRefCount(){return refs;}
 float QMaterialAlpha(){return opacity;}
 void SetMaterialAlpha(float v){opacity=v;}
};
enum class ActorValue{kInvisibility};
struct PlayerCharacter{
 bool drawn=true;
 float opacity=1.f,invisible=0.f;
 NiNode root;
 NiNode* Get3D(bool){return &root;}
 bool IsWeaponDrawn(){return drawn;}
 float GetAlpha(){return opacity;}
 float GetActorValue(ActorValue){return invisible;}
};
struct BSGeometry:NiAVObject{
 struct States {enum State{kProperty,kEffect};};

 BSGeometry* AsGeometry()override{return this;}
 struct Geometry{NiPointer<NiProperty> properties[2];NiPointer<SkinInstance> skinInstance;} geometry;
 Geometry& GetGeometryRuntimeData(){return geometry;}
 struct ModelData{NiAVObject::Bound modelBound;} modelData;
 ModelData& GetModelData(){return modelData;}
};
}
template<class T>T netimmerse_cast(RE::NiProperty* p){return dynamic_cast<T>(p);}
