#pragma once
#include <cstdint>
#include <cstdlib>
#include <string>
#include <utility>
namespace RE {
using FormID=std::uint32_t;
using BSFixedString=std::string;
struct NiColor{float red,green,blue;};
struct NiPoint3{float x,y,z;};
struct NiTransform{
 NiPoint3 translate{};
 NiPoint3 operator*(const NiPoint3& p) const{return {p.x+translate.x,p.y+translate.y,p.z+translate.z};}
 NiTransform operator*(const NiTransform& rhs) const{return {{translate.x+rhs.translate.x,translate.y+rhs.translate.y,translate.z+rhs.translate.z}};}
};
struct NiNode;
struct BSGeometry;
struct NiAVObject{
 BSFixedString name;
 NiTransform local{},world{};
 NiNode* parent{};
 virtual BSGeometry* AsGeometry(){return nullptr;}
 virtual NiNode* AsNode(){return nullptr;}
 virtual NiAVObject* GetObjectByName(const BSFixedString& n){return name==n?this:nullptr;}
 bool culled{};
 void SetAppCulled(bool b){culled=b;}
};
struct NiNode:NiAVObject {
 NiAVObject* childBone{};
 int children{};
 NiNode* AsNode() override{return this;}
 NiAVObject* GetObjectByName(const BSFixedString& n) override{if(name==n)return this;return childBone?childBone->GetObjectByName(n):nullptr;}
 void AttachChild(NiAVObject* n,bool){n->parent=this;++children;}
 void DetachChild(NiAVObject* n){n->parent=nullptr;--children;}
};
struct NiLight:NiAVObject{};
struct NiPointLight:NiLight{
 struct{NiColor ambient{},diffuse{};NiPoint3 radius{};float fade{};} d{};
 auto& GetLightRuntimeData(){return d;}
};
struct BSLight{};
struct ShadowSceneNode{int active=0;};
template<class T> class NiPointer {
 T* p{};
public:
 NiPointer()=default;explicit NiPointer(T* a):p(a){}
 NiPointer(NiPointer&& a):p(std::exchange(a.p,nullptr)){}
 NiPointer& operator=(NiPointer&& a){p=std::exchange(a.p,nullptr);return *this;}
 T* operator->() const{return p;}
 T* get() const{return p;}
 explicit operator bool() const{return p!=nullptr;}
 void reset(T* a=nullptr){p=a;}
};
struct NiSkinData {
 struct BoneData {NiTransform skinToBone;};
 std::uint32_t bones{};
 BoneData* boneData{};
};
struct NiSkinInstance {
 NiAVObject** bones{};
 NiPointer<NiSkinData> skinData;
};
struct BSGeometry:NiAVObject {
 struct{NiPointer<NiSkinInstance> skinInstance;} geometry;
 struct{struct{NiPoint3 center;} modelBound;} model;
 BSGeometry* AsGeometry() override{return this;}
 auto& GetGeometryRuntimeData(){return geometry;}
 auto& GetModelData(){return model;}
};
template<class T>T* malloc(std::size_t n){return static_cast<T*>(std::malloc(n));}
struct TESObjectCELL{FormID id{1};FormID GetFormID()const{return id;}};
struct PlayerCharacter{
 NiNode* root{};
 TESObjectCELL* cell{};
 NiAVObject* Get3D(bool){return root;}
 TESObjectCELL* GetParentCell(){return cell;}
};
}
