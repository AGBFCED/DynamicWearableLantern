#pragma once
#include <array>
#include <string>
#include <vector>
#include <utility>
namespace RE{
struct NiNode;struct BSGeometry;
struct NiPoint3{float x{},y{},z{};};
struct NiTransform{
 NiPoint3 translate{};float scale{1};
 NiTransform Invert()const{return {{-translate.x/scale,-translate.y/scale,-translate.z/scale},1/scale};}
 NiTransform operator*(const NiTransform& o)const{return {{translate.x+scale*o.translate.x,translate.y+scale*o.translate.y,translate.z+scale*o.translate.z},scale*o.scale};}
 NiPoint3 operator*(const NiPoint3& p)const{return {translate.x+scale*p.x,translate.y+scale*p.y,translate.z+scale*p.z};}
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
 void CreateDeepCopy(NiPointer<NiObject>& o)override;
};
inline void NiAVObject::Update(NiUpdateData&){world=parent?parent->world*local:local;worldBound.center=world.translate;worldBound.radius=badUpdate?0.f:1.f;}
struct SkinData{unsigned bones=1;};
struct SkinInstance{
 NiAVObject** bones=nullptr;SkinData* skinData=nullptr;
 void* skinPartition=nullptr;const NiTransform** boneWorldTransforms=nullptr;NiAVObject* rootParent=nullptr;
 void* boneMatrices=nullptr;void* prevBoneMatrices=nullptr;void* skinToWorldWorldToSkinMatrix=nullptr;
};
using NiSkinInstance=SkinInstance;
struct BSGeometry:NiAVObject{
 BSGeometry* AsGeometry()override{return this;}
 struct Geometry{NiPointer<SkinInstance> skinInstance;} geometry;
 Geometry& GetGeometryRuntimeData(){return geometry;}
 struct ModelData{NiAVObject::Bound modelBound;} modelData;
 ModelData& GetModelData(){return modelData;}
};
inline void NiNode::CreateDeepCopy(NiPointer<NiObject>& o){
 auto* n=new NiNode;n->badUpdate=badUpdate;
 for(auto c:kids){auto* v=new BSGeometry;v->name=c->name;v->culled=c->culled;
  if(auto* g=c->AsGeometry())if(auto* source=g->geometry.skinInstance.get()){
   if(deepAlias)v->geometry.skinInstance.reset(source);
   else {
    auto* p=new SkinInstance(*source);
    p->bones=new NiAVObject*[1]{source->bones[0]};
    p->boneWorldTransforms=new const NiTransform*[1]{source->boneWorldTransforms[0]};
    v->geometry.skinInstance.reset(p);
   }
  }
  n->AttachChild(v,true);
 }
 o.reset(n);
}
namespace BSResource{enum class ErrorCode{kNone,kError};}
}
