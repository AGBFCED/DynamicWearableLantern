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
 struct SavedVisual{RE::NiPointer<RE::NiAVObject> object;bool wasCulled;};
 std::array<RE::NiPointer<RE::NiNode>,2> visuals{};
 std::array<RE::NiPointer<RE::NiNode>,2> parents{},sockets{};
 int currentFamily=-1;
 RE::NiPointer<RE::NiAVObject> original;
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
 static RE::NiPointer<RE::NiNode> Asset(int family,unsigned part){
  auto path=std::string("DWL\\Held\\")+familyNames[family]+(part?"\\Display_Swing.nif":"\\Display_Anchor.nif");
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
  return RE::NiPointer<RE::NiNode>{n};
 }
 static bool Validate(RE::NiNode* proxy,RE::NiAVObject* armor,RE::NiNode* bone,std::vector<SavedVisual>& originals){
  if(!proxy||proxy->GetAppCulled())return false;
  unsigned matched=0;
  for(const auto& child:proxy->GetChildren()){
   if(!child)continue;
   const char* name=child->name.c_str();
   auto* geo=child->AsGeometry();
   if(!name||!geo||child->GetAppCulled()||geo->GetGeometryRuntimeData().skinInstance||
     std::string_view(name).find("Flame")!=std::string_view::npos)return false;
   auto* old=armor->GetObjectByName(child->name);
   auto* oldGeo=old?old->AsGeometry():nullptr;
   auto* skin=oldGeo?oldGeo->GetGeometryRuntimeData().skinInstance.get():nullptr;
   if(!skin||!skin->bones||!skin->skinData||skin->skinData->bones!=1||skin->bones[0]!=bone||!Under(old,armor))return false;
   if(std::any_of(originals.begin(),originals.end(),[&](const auto& e){return e.object.get()==old;}))return false;
   originals.push_back({RE::NiPointer<RE::NiAVObject>{old},old->GetAppCulled()});
   if(++matched>32)return false;
  }
  return matched>0;
 }
 static void CountCovered(RE::NiAVObject* obj,const std::vector<SavedVisual>& originals,unsigned depth,unsigned& bodies,bool& valid){
  if(!obj||depth>32||!valid)return;
  if(auto* n=obj->AsNode()){
   for(const auto& child:n->GetChildren())CountCovered(child.get(),originals,depth+1,bodies,valid);
   return;
  }
  if(obj->AsGeometry()){
   const char* label=obj->name.c_str();
   if(label&&std::string_view(label)=="DWL_Held_EmbeddedFlame")return;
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
 enum class Status { Off, Waiting, Active, Fallback };
 void Clear(){
  for(unsigned i=0;i<visuals.size();++i){Detach(visuals[i].get(),parents[i].get());visuals[i].reset();}
  for(auto& v:oldShapes)if(v.object)v.object->SetAppCulled(v.wasCulled);
  oldShapes.clear();original.reset();currentFamily=-1;
  for(auto& p:parents)p.reset();
  for(auto& p:sockets)p.reset();
 }
 void Reset(){Clear();nextTry={};}
 Status Sync(RE::NiAVObject* actorRoot,RE::NiAVObject* armor,RE::NiNode* swing,int family,bool enabled,Clock::time_point now){
  if(!enabled||!actorRoot||family<0||family>=static_cast<int>(familyNames.size())){Reset();return Status::Off;}
  if(!armor||!BoneName(swing,"DWL_Held_SMP_Swing")){Clear();return Status::Waiting;}
  auto* grip=swing->parent;
  if(!grip||!grip->parent||!BoneName(grip,"DWL_Held_Grip")||!Under(swing,actorRoot)){Clear();return Status::Fallback;}
  RE::NiNode* anchor=nullptr;
  for(const auto& child:grip->GetChildren()){
   auto* n=child?child->AsNode():nullptr;
   if(n!=swing&&BoneName(n,"DWL_Held_SMP_Anchor")){
    if(anchor){Clear();return Status::Fallback;}
    anchor=n;
   }
  }
  if(!anchor||!Under(anchor,actorRoot)){Clear();return Status::Fallback;}
  // Prefer same-frame attachment to independent grafted nodes. If the bones
  // are children of the biped clone, attach to the normal 3P root and read
  // the same live bone transforms without inheriting biped hide flags.
  const bool grafted=!Under(anchor,armor)&&!Under(swing,armor);
  auto* scene=actorRoot->AsNode();
  if(!grafted&&(!scene||Under(scene,armor))){Clear();return Status::Fallback;}
  auto* anchorParent=grafted?anchor:scene;
  auto* swingParent=grafted?swing:scene;
  if(original.get()==armor&&currentFamily==family&&sockets[0].get()==anchor&&sockets[1].get()==swing&&
     parents[0].get()==anchorParent&&parents[1].get()==swingParent&&visuals[0]&&visuals[1]&&
     visuals[0]->parent==anchorParent&&visuals[1]->parent==swingParent&&!visuals[0]->GetAppCulled()&&!visuals[1]->GetAppCulled()){
   if(!Refresh(visuals[0].get(),anchorParent,anchor)||!Refresh(visuals[1].get(),swingParent,swing)){Clear();return Status::Fallback;}
   for(auto& v:oldShapes)if(!v.object->GetAppCulled())v.object->SetAppCulled(true);
   return Status::Active;
  }
  Clear();
  if(now<nextTry)return Status::Fallback;
  nextTry=now+std::chrono::seconds(2);
  auto a=Asset(family,0),s=Asset(family,1);
  std::vector<SavedVisual> checked;
  if(!Validate(a.get(),armor,anchor,checked)||!Validate(s.get(),armor,swing,checked))return Status::Fallback;
  unsigned bodies=0;bool valid=true;CountCovered(armor,checked,0,bodies,valid);
  if(!valid||bodies!=checked.size())return Status::Fallback;
  anchorParent->AttachChild(a.get(),true);
  swingParent->AttachChild(s.get(),true);
  if(a->parent!=anchorParent||s->parent!=swingParent||!Refresh(a.get(),anchorParent,anchor)||!Refresh(s.get(),swingParent,swing)){
   Detach(a.get(),anchorParent);Detach(s.get(),swingParent);return Status::Fallback;
  }
  original.reset(armor);currentFamily=family;
  parents[0].reset(anchorParent);parents[1].reset(swingParent);sockets[0].reset(anchor);sockets[1].reset(swing);
  visuals={std::move(a),std::move(s)};oldShapes=std::move(checked);
  for(auto& v:oldShapes)v.object->SetAppCulled(true);
  return Status::Active;
 }
};
}
