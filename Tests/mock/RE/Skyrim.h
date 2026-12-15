#pragma once
#include <cstdint>
#include <cstdlib>
#include <string>
#include <utility>
#include <array>
namespace RE {
using FormID=std::uint32_t;
using BSFixedString=std::string;
struct NiColor{float red,green,blue;};
struct NiPoint3{float x,y,z;};
struct NiTransform{
 NiPoint3 translate{};
 float scale{1.f};
 NiPoint3 operator*(const NiPoint3& p) const{return {scale*p.x+translate.x,scale*p.y+translate.y,scale*p.z+translate.z};}
 NiTransform Invert() const{return {{-translate.x/scale,-translate.y/scale,-translate.z/scale},1.f/scale};}
 NiTransform operator*(const NiTransform& rhs) const{return {(*this)*rhs.translate,scale*rhs.scale};}
};
struct NiNode;
struct BSGeometry;
template<class T> class NiPointer;
struct NiUpdateData {float time{};};
struct Main {static float QFrameAnimTime(){return 100.f;}};
struct NiTimeController {
 enum class Flag{kManagerControlled};
 struct{bool any(Flag) const{return false;}} flags;
 NiTimeController* GetNext(){return nullptr;} void Start(float){} void Stop(){}
};
struct NiObject {
 virtual ~NiObject()=default;
 virtual NiNode* AsNode(){return nullptr;}
 virtual void CreateDeepCopy(NiPointer<NiObject>&){}
};
struct NiAVObject:NiObject{
 BSFixedString name;
 NiTransform local{},world{};
 NiNode* parent{};
 virtual BSGeometry* AsGeometry(){return nullptr;}
 virtual NiNode* AsNode(){return nullptr;}
 virtual NiAVObject* GetObjectByName(const BSFixedString& n){return name==n?this:nullptr;}
 NiTimeController* GetControllers(){return nullptr;}
 unsigned updates{};
 void Update(NiUpdateData&){++updates;}
 bool culled{};
 void SetAppCulled(bool b){culled=b;}
 bool GetAppCulled() const{return culled;}
};
struct NiNode:NiAVObject {
 NiAVObject* childBone{};
 int children{};
 NiNode* AsNode() override{return this;}
 void CreateDeepCopy(NiPointer<NiObject>&) override;
 std::array<NiPointer<NiAVObject>,1> GetChildren() const;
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
 const NiTransform** boneWorldTransforms{};
};
struct BSGeometry:NiAVObject {
 struct{NiPointer<NiSkinInstance> skinInstance;} geometry;
 struct{struct{NiPoint3 center;} modelBound;} model;
 BSGeometry* AsGeometry() override{return this;}
 auto& GetGeometryRuntimeData(){return geometry;}
 auto& GetModelData(){return model;}
};
template<class T>T* malloc(std::size_t n){return static_cast<T*>(std::malloc(n));}
inline std::array<NiPointer<NiAVObject>,1> NiNode::GetChildren() const{return {NiPointer<NiAVObject>(childBone)};}
inline void NiNode::CreateDeepCopy(NiPointer<NiObject>& p){p.reset(new NiNode());}
struct TESForm{};
struct TESObjectARMO:TESForm{};
struct TESObjectARMA:TESForm{};
struct BipedAnim{struct Part{TESForm* item{};NiPointer<NiAVObject> partClone;TESObjectARMA* addon{};}; std::array<Part,2> objects;};
struct TESObjectCELL{FormID id{1};FormID GetFormID()const{return id;}};
struct PlayerCharacter{
 NiNode* root{};
 TESObjectCELL* cell{};
 BipedAnim* biped{};
 BipedAnim* GetBiped(bool){return biped;}
 NiAVObject* Get3D(bool){return root;}
 TESObjectCELL* GetParentCell(){return cell;}
};
}
