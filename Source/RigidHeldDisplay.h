#pragma once
#include <RE/Skyrim.h>
#ifndef DWL_RIGID_HOST_TEST
#include <REL/Relocation.h>
#endif
#include <cstdint>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <string>
#include <vector>

namespace dwl {
class RigidHeldDisplay {
 using Clock=std::chrono::steady_clock;
 struct BoundSkin{RE::NiPointer<RE::NiSkinInstance> skin,source;RE::NiPointer<RE::NiAVObject> root;};
 std::vector<BoundSkin> boundSkins;
 bool physics=false;
 struct SavedVisual{RE::NiPointer<RE::NiAVObject> object;bool wasCulled,flame;};
 std::array<RE::NiPointer<RE::NiNode>,2> visuals{};
 std::array<RE::NiPointer<RE::NiNode>,2> parents{},sockets{};
 int currentFamily=-1;
 RE::NiPointer<RE::NiAVObject> original,proxyFlame;
 std::vector<SavedVisual> oldShapes;
 Clock::time_point nextTry{};
 // Same ordered IDs as HeldLantern.h/ESP; includes no runtime filesystem access.
 static constexpr std::array<const char*,7> familyNames{
  "Imperial","Nordic","Dunmer","Altmer","Dwemer","Khajiit","Argonian"};
 static bool Under(const RE::NiAVObject* node,const RE::NiAVObject* root){
  if(!root)return false;
  for(unsigned i=0;node&&i<48;++i,node=node->parent)if(node==root)return true;
  return false;
 }
 static bool BoneName(const RE::NiNode* node,std::string_view wanted){
  const char* p=node?node->name.c_str():nullptr;
  if(!p)return false;
  const std::string_view s=p;
  if(s==wanted)return true;
  constexpr std::string_view prefix="hdtSSEPhysics_AutoRename_Armor_";
  if(!s.starts_with(prefix))return false;
  const auto tail=s.substr(prefix.size());
  if(tail.size()!=9+wanted.size()||tail[8]!=' '||tail.substr(9)!=wanted)return false;
  for(unsigned i=0;i<8;++i){
   const unsigned char c=tail[i];
   if(!((c>='0'&&c<='9')||(c>='A'&&c<='F')||(c>='a'&&c<='f')))return false;
  }
  return true;
 }
 static RE::NiPointer<RE::NiNode> Asset(int family,unsigned part,RE::NiPointer<RE::NiNode>* cached=nullptr){
  auto path=std::string("DWL\\Held\\")+familyNames[family]+(part==2?"\\Display_Physics.nif":part?"\\Display_Swing.nif":"\\Display_Anchor.nif");
  RE::NiPointer<RE::NiNode> model;
#ifdef DWL_RIGID_HOST_TEST
  if(!DWLMockDemand(path.c_str(),model)||!model)return {};
#else
  // CommonLibSSE-NG v3.5.3 lacks the public BSModelDB wrapper. The
  // upstream CommonLib implementation supplies SE relocation 74040 and
  // the exact 12-byte DBTraits::ArgsType ABI. Plugin entry gates 1.5.97.
  struct LoadArgs {
   std::uint32_t lodMult{0},textureLoadLevel{3};
   bool unk8{true},unk9{false},unkA{true},postProcess{true};
  };
  static_assert(sizeof(LoadArgs)==0xC);
  using Load=std::int32_t(*)(const char*,RE::NiPointer<RE::NiNode>&,const LoadArgs&);
  const REL::Relocation<Load> demand{REL::ID(74040)};
  if(demand(path.c_str(),model,LoadArgs{})!=0||!model)return {};
#endif
  RE::NiPointer<RE::NiObject> copy;
  model->CreateDeepCopy(copy);
  auto* n=copy?copy->AsNode():nullptr;
  if(!n||n==model.get()||n->parent)return {};
  if(cached)*cached=model;
  return RE::NiPointer<RE::NiNode>{n};
 }
 static bool Validate(RE::NiNode* proxy,RE::NiAVObject* armor,RE::NiNode* bone,bool swing,
                      std::vector<SavedVisual>& originals,RE::NiAVObject*& foundFlame){
  if(!proxy||proxy->GetAppCulled())return false;
  unsigned matched=0;
  for(const auto& child:proxy->GetChildren()){
   if(!child)continue;
   const char* name=child->name.c_str();
   auto* geo=child->AsGeometry();
   if(!name||!geo||geo->GetGeometryRuntimeData().skinInstance)return false;
   const bool flame=std::string_view(name)=="DWL_RenderEmbeddedFlame";
   if(flame){if(!swing||foundFlame||!child->GetAppCulled())return false;foundFlame=child.get();}
   else if(child->GetAppCulled()||std::string_view(name).find("Flame")!=std::string_view::npos)return false;
   auto* old=flame?armor->GetObjectByName(RE::BSFixedString("DWL_Held_EmbeddedFlame")):armor->GetObjectByName(child->name);
   auto* oldGeo=old?old->AsGeometry():nullptr;
   auto* skin=oldGeo?oldGeo->GetGeometryRuntimeData().skinInstance.get():nullptr;
   if(!skin||!skin->bones||!skin->skinData||skin->skinData->bones!=1||skin->bones[0]!=bone||!Under(old,armor))return false;
   if(std::any_of(originals.begin(),originals.end(),[&](const auto& e){return e.object.get()==old;}))return false;
   originals.push_back({RE::NiPointer<RE::NiAVObject>{old},old->GetAppCulled(),flame});
   if(++matched>32)return false;
  }
  return matched>(swing?1u:0u)&&(!swing||foundFlame);
 }
 static RE::NiSkinInstance* Skin(RE::NiAVObject* object){
  auto* geometry=object?object->AsGeometry():nullptr;
  return geometry?geometry->GetGeometryRuntimeData().skinInstance.get():nullptr;
 }
 static bool BindPhysics(RE::NiNode* preview,RE::NiNode* model,RE::NiAVObject* originalArmor,
  RE::NiAVObject* playerRoot,RE::NiNode* swing,RE::NiAVObject*& flame,
  std::vector<SavedVisual>& originals,std::vector<BoundSkin>& skins){
  if(!preview||!model||preview->GetAppCulled())return false;
  unsigned bodies=0;
  const auto inspect=[&](auto&& visit,RE::NiAVObject* obj,unsigned depth)->bool{
   if(!obj)return true;
   if(depth>16)return false;
   if(auto* node=obj->AsNode()){
    for(const auto& child:node->GetChildren())if(!visit(visit,child.get(),depth+1))return false;
    return true;
   }
   auto* proxy=Skin(obj);
   const char* id=obj->name.c_str();
   if(!proxy||!id||skins.size()>=16)return false;
   const bool isFlame=std::string_view(id)=="DWL_RenderEmbeddedFlame";
   if(isFlame){if(flame||!obj->GetAppCulled())return false;flame=obj;}
   else{if(obj->GetAppCulled())return false;++bodies;}
   auto* source=originalArmor->GetObjectByName(isFlame?RE::BSFixedString("DWL_Held_EmbeddedFlame"):obj->name);
   auto* previous=Skin(source);
   auto* cached=Skin(model->GetObjectByName(obj->name));
   const auto one=[](const auto* x){return x&&x->skinData&&x->skinPartition&&x->skinData->bones==1&&x->bones&&x->boneWorldTransforms;};
   if(!source||!Under(source,originalArmor)||!one(proxy)||!one(previous)||!cached||
      proxy==previous||proxy==cached||proxy->bones==previous->bones||proxy->bones==cached->bones||
      proxy->boneWorldTransforms==previous->boneWorldTransforms||proxy->boneWorldTransforms==cached->boneWorldTransforms||
      previous->bones[0]!=swing||previous->boneWorldTransforms[0]!=&swing->world||
      !Under(previous->rootParent,playerRoot))return false;
   const std::array<void*,3> own{proxy->boneMatrices,proxy->prevBoneMatrices,proxy->skinToWorldWorldToSkinMatrix};
   for(const auto* x:{cached,previous})for(auto* ptr:own)
    if(ptr&&(ptr==x->boneMatrices||ptr==x->prevBoneMatrices||ptr==x->skinToWorldWorldToSkinMatrix))return false;
   if(std::any_of(originals.begin(),originals.end(),[&](const auto& x){return x.object.get()==source;}))return false;
   // Only the detached, independently cloned display skin is changed.
   // The original FSMP skin, original bone and cached NIF stay untouched.
   proxy->bones[0]=swing;
   proxy->boneWorldTransforms[0]=previous->boneWorldTransforms[0];
   proxy->rootParent=previous->rootParent;
   originals.push_back({RE::NiPointer<RE::NiAVObject>{source},source->GetAppCulled(),isFlame});
   skins.push_back({RE::NiPointer<RE::NiSkinInstance>{proxy},RE::NiPointer<RE::NiSkinInstance>{previous},RE::NiPointer<RE::NiAVObject>{previous->rootParent}});
   return true;
  };
  return inspect(inspect,preview,0)&&flame&&bodies>0;
 }
 static bool StillBound(const std::vector<BoundSkin>& skins,RE::NiNode* swing){
  return !skins.empty()&&swing&&std::all_of(skins.begin(),skins.end(),[&](const auto& x){
   return x.skin&&x.source&&x.root&&x.skin->bones&&x.source->bones&&x.skin->boneWorldTransforms&&x.source->boneWorldTransforms&&
    x.skin->bones[0]==swing&&x.source->bones[0]==swing&&x.skin->boneWorldTransforms[0]==&swing->world&&
    x.source->boneWorldTransforms[0]==&swing->world&&x.skin->rootParent==x.root.get()&&x.source->rootParent==x.root.get();
  });
 }
 static void CountCovered(RE::NiAVObject* obj,const std::vector<SavedVisual>& originals,unsigned depth,unsigned& bodies,bool& valid){
  if(!obj||depth>32||!valid)return;
  if(auto* n=obj->AsNode()){
   for(const auto& child:n->GetChildren())CountCovered(child.get(),originals,depth+1,bodies,valid);
   return;
  }
  if(obj->AsGeometry()){
   ++bodies;
   valid=std::any_of(originals.begin(),originals.end(),[&](const auto& e){return e.object.get()==obj;});
  }
 }
 static void Detach(RE::NiNode* n,RE::NiNode* expected){
  if(n&&expected&&n->parent==expected)expected->DetachChild(n);
 }
 static bool Refresh(RE::NiNode* n,RE::NiNode* parent,RE::NiNode* socket){
  if(!n||!parent||!socket||n->parent!=parent)return false;
  if(parent!=socket){
   if(!std::isfinite(socket->world.scale)||socket->world.scale<.05f||socket->world.scale>10.f||
      !std::isfinite(parent->world.scale)||parent->world.scale<.05f||parent->world.scale>10.f)return false;
   const auto local=parent->world.Invert()*socket->world;
   const auto p=local.translate;
   if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)||p.x*p.x+p.y*p.y+p.z*p.z>62500.f)return false;
   n->local=local;
  }
  RE::NiUpdateData update{};
  n->Update(update);
  const auto b=n->worldBound;
  return std::isfinite(b.center.x)&&std::isfinite(b.center.y)&&std::isfinite(b.center.z)&&
   std::isfinite(b.radius)&&b.radius>0.f&&b.radius<200.f;
 }
public:
 enum class Status { Off, Waiting, Active, Fallback, Physics };
 static constexpr bool InUse(Status s){return s==Status::Active||s==Status::Physics;}
 void Clear(bool useLiveFuel=false,bool lit=false){
  for(unsigned i=0;i<visuals.size();++i){Detach(visuals[i].get(),parents[i].get());visuals[i].reset();}
  for(auto& v:oldShapes)if(v.object)v.object->SetAppCulled(v.flame&&useLiveFuel?!lit:v.wasCulled);
  oldShapes.clear();boundSkins.clear();physics=false;original.reset();proxyFlame.reset();currentFamily=-1;
  for(auto& p:parents)p.reset();
  for(auto& p:sockets)p.reset();
 }
 void Reset(){Clear();nextTry={};}
 struct VisualSocket{RE::NiNode* bone{};RE::NiPoint3 center{};};
 VisualSocket LightSocket(const RE::NiAVObject* clone)const{
  if(physics||!clone||original.get()!=clone)return {};
  auto* flame=proxyFlame?proxyFlame->AsGeometry():nullptr;
  if(!flame||!visuals[1]||flame->parent!=visuals[1].get()||visuals[1]->parent!=parents[1].get())return {};
  return {visuals[1].get(),flame->local*flame->GetModelData().modelBound.center};
 }
 bool Sample(RE::NiAVObject* actorRoot){
  if(!actorRoot||!original||!proxyFlame||!Under(sockets[0].get(),actorRoot)||!Under(sockets[1].get(),actorRoot))return false;
  return Refresh(visuals[0].get(),parents[0].get(),sockets[0].get())&&
    (physics?StillBound(boundSkins,sockets[1].get()):Refresh(visuals[1].get(),parents[1].get(),sockets[1].get()));
 }
 Status Sync(RE::NiAVObject* actorRoot,RE::NiAVObject* armor,RE::NiNode* swing,int family,bool enabled,bool lit,Clock::time_point now){
  if(!enabled||!actorRoot||family<0||family>=static_cast<int>(familyNames.size())){Clear(original.get()==armor,lit);nextTry={};return Status::Off;}
  if(!armor||!BoneName(swing,"DWL_Held_SMP_Swing")){Clear(original.get()==armor,lit);return Status::Waiting;}
  auto* grip=swing->parent;
  if(!grip||!grip->parent||!BoneName(grip,"DWL_Held_Grip")||!Under(swing,actorRoot)){Clear(original.get()==armor,lit);return Status::Fallback;}
  RE::NiNode* anchor=nullptr;
  for(const auto& child:grip->GetChildren()){
   auto* n=child?child->AsNode():nullptr;
   if(n!=swing&&BoneName(n,"DWL_Held_SMP_Anchor")){
    if(anchor){Clear(original.get()==armor,lit);return Status::Fallback;}
    anchor=n;
   }
  }
  if(!anchor||!Under(anchor,actorRoot)){Clear(original.get()==armor,lit);return Status::Fallback;}
  // Keep sampled poses outside the biped and out of animation traversal
  // through the physics bones. HDT can write their world matrices directly,
  // without propagating its final transform down to newly attached children.
  auto* scene=actorRoot->AsNode();
  if(!scene||Under(scene,armor)){Clear(original.get()==armor,lit);return Status::Fallback;}
  auto* anchorParent=scene;
  auto* swingParent=scene;
  if(original.get()==armor&&currentFamily==family&&sockets[0].get()==anchor&&sockets[1].get()==swing&&
     parents[0].get()==anchorParent&&parents[1].get()==swingParent&&visuals[0]&&visuals[1]&&proxyFlame&&
     visuals[0]->parent==anchorParent&&visuals[1]->parent==swingParent&&!visuals[0]->GetAppCulled()&&!visuals[1]->GetAppCulled()){
   if(!Sample(actorRoot)){Clear(original.get()==armor,lit);return Status::Fallback;}
   proxyFlame->SetAppCulled(!lit);
   for(auto& v:oldShapes)if(!v.object->GetAppCulled())v.object->SetAppCulled(true);
   return physics?Status::Physics:Status::Active;
  }
  Clear(original.get()==armor,lit);
  if(now<nextTry)return Status::Fallback;
  nextTry=now+std::chrono::seconds(2);
  auto a=Asset(family,0);
  if(!a)return Status::Fallback;
  std::vector<SavedVisual> checked;
  RE::NiAVObject* foundFlame=nullptr;
  if(!Validate(a.get(),armor,anchor,false,checked,foundFlame))return Status::Fallback;
  const auto anchorShapes=checked;
  RE::NiPointer<RE::NiNode> cachedPhysics;
  auto s=Asset(family,2,&cachedPhysics);
  std::vector<BoundSkin> bound;
  bool sameFrame=s&&BindPhysics(s.get(),cachedPhysics.get(),armor,actorRoot,swing,foundFlame,checked,bound);
  auto attach=[&](bool nativeSkin){
   unsigned bodies=0;bool valid=true;CountCovered(armor,checked,0,bodies,valid);
   if(!valid||bodies!=checked.size()||!s||!foundFlame)return false;
   anchorParent->AttachChild(a.get(),true);
   swingParent->AttachChild(s.get(),true);
   if(a->parent!=anchorParent||s->parent!=swingParent||!Refresh(a.get(),anchorParent,anchor)||
      !Refresh(s.get(),swingParent,nativeSkin?swingParent:swing)||(nativeSkin&&!StillBound(bound,swing))){
    Detach(a.get(),anchorParent);Detach(s.get(),swingParent);return false;
   }
   return true;
  };
  if(!sameFrame||!attach(true)){
   // No modification of original visibility until one whole path succeeds.
   sameFrame=false;s.reset();bound.clear();checked=anchorShapes;foundFlame=nullptr;
   s=Asset(family,1);
   if(!Validate(s.get(),armor,swing,true,checked,foundFlame)||!attach(false))return Status::Fallback;
  }
  physics=sameFrame;boundSkins=std::move(bound);
  proxyFlame.reset(foundFlame);proxyFlame->SetAppCulled(!lit);
  original.reset(armor);currentFamily=family;
  parents[0].reset(anchorParent);parents[1].reset(swingParent);sockets[0].reset(anchor);sockets[1].reset(swing);
  visuals={std::move(a),std::move(s)};oldShapes=std::move(checked);
  for(auto& v:oldShapes)v.object->SetAppCulled(true);
  return physics?Status::Physics:Status::Active;
 }
};
}
