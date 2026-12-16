#pragma once
#include <RE/Skyrim.h>
#include <REL/Relocation.h>
#include <atomic>
#include <chrono>
#include <memory>
#include "LanternArms.h"
#include "HeldLantern.h"
#include "HeldMotion.h"
#include "HeldPoseMath.h"

namespace dwl::livearm {
using Clock=std::chrono::steady_clock;
struct Gesture {
 RE::NiAVObject* root{};
 std::array<RE::NiNode*,3> chain{};
 Clock::time_point start{};
 int position{};
 MotionVerb verb{};
 heldpose::V shieldDown{},flameLocal{};
 bool hasFlame{},wristOnly{};
};
inline std::atomic<std::shared_ptr<const Gesture>> current;
inline std::atomic_bool live{false},holdLive{false};
inline std::atomic<std::shared_ptr<const Gesture>> holdPose;
inline std::uintptr_t expectedNodeVTable{};
inline std::atomic_bool installed{false};

using Update=void(*)(RE::NiNode*,RE::NiUpdateData&,std::uint32_t);
using WorldUpdate=void(*)(RE::NiNode*,RE::NiUpdateData*);
inline std::array<Update,3> original{};
inline WorldUpdate worldOriginal{};
inline thread_local RE::NiNode* inside{};

inline M HeldMatrix(const RE::NiMatrix3& r){
 M m{};for(unsigned y=0;y<3;++y)for(unsigned x=0;x<3;++x)m[y][x]=r.entry[y][x];return m;
}
inline heldpose::V HeldVector(const RE::NiPoint3& p){return {p.x,p.y,p.z};}
inline heldpose::V HeldSegment(RE::NiNode* a,RE::NiNode* b){
 RE::NiPoint3 offset{};
 for(unsigned i=0;b&&i<12;++i){
  if(b==a)return HeldVector(offset);
  offset=b->local*offset;b=b->parent;
 }
 return {};
}
inline M PoseHeldCarry(const M& base,const Gesture& hold,int joint){
 using namespace heldpose;
 if(joint<0||joint>2)return base;
 auto* node=hold.chain[joint];
 if(!node||!node->parent||!hold.root)return base;
 const auto root=HeldMatrix(hold.root->world.rotate);
 const auto parent=HeldMatrix(node->parent->world.rotate);
 if(joint==2){
  const auto down=ToLocal(parent,V{0,0,-1});
  if(Dot(hold.shieldDown,hold.shieldDown)<.5f||Dot(UnitV(Apply(base,hold.shieldDown)),UnitV(down))<-.34f)return base;
  return Aim(base,hold.shieldDown,down,1.f);
 }
 if(hold.wristOnly)return base;
 // Use real bone axes, not a guessed X/Y/Z local bend. Left upper
 // arm stays low; elbow bends forward/up like a torch carry.
 const V axis=joint==0?V{-.15f,.31f,-.93f}:V{-.13f,.67f,.73f};
 return Aim(base,HeldSegment(node,hold.chain[joint+1]),ToLocal(parent,Apply(root,axis)),.98f);
}
inline M PoseHeldAction(const M& base,const Gesture& action,const Gesture* hold,int joint,float t){
 using namespace heldpose;
 if(joint<0||joint>=2||!hold||hold->root!=action.root)return base;
 auto* node=action.chain[joint];
 auto* shoulder=action.chain[0];
 if(!node||!node->parent||!shoulder||!shoulder->parent||!action.root)return base;
 const auto root=HeldMatrix(action.root->world.rotate);
 const auto parent=HeldMatrix(node->parent->world.rotate);
 const auto from=HeldVector(shoulder->parent->world*shoulder->local.translate);
 const auto scale=std::abs(action.root->world.scale);
 if(!(scale>.25f&&scale<4.f))return base;
 const float a=Len(HeldSegment(action.chain[0],action.chain[1]))*scale;
 const float b=Len(HeldSegment(action.chain[1],action.chain[2]))*scale;
 const auto actorOrigin=HeldVector(action.root->world.translate);
 const auto actorSpace=[&](V w){return ToLocal(root,w-actorOrigin);};
 if(!hold->chain[0]||!hold->chain[0]->parent||!hold->chain[2])return base;
 const auto left=actorSpace(HeldVector(hold->chain[0]->parent->world*hold->chain[0]->local.translate));
 const auto* hand=hold->chain[2];
 const auto& hw=hand->world;
 const auto flame=hold->hasFlame?actorSpace(HeldVector(hw.translate)+Apply(HeldMatrix(hw.rotate),hold->flameLocal*hw.scale)):
  actorSpace(HeldVector(hw.translate))+V{0,3.f,-8.f}*scale;
 const auto route=FrontRoute(actorSpace(from),left,flame,a,b,t,action.verb==MotionVerb::Snuff);
 const auto dir=joint==0?route.bones.upper:route.bones.lower;
 if(Len(dir)<1.f)return base;
 const auto limb=HeldSegment(node,action.chain[joint+1]);
 const auto rot=Aim(base,limb,ToLocal(parent,Apply(root,dir)),Ease(std::min(t,1.f-t)/.15f));
 const auto start=actorSpace(HeldVector(node->parent->world*node->local.translate));
 const auto end=start+ToLocal(root,Apply(parent,Apply(rot,limb*std::abs(node->parent->world.scale*node->local.scale))));
 return ClearTorso(start,end,route.side,route.front)?rot:base;
}

template<class Next>
void WithGesture(RE::NiNode* node,Next&& next){
 if((!live.load(std::memory_order_relaxed)&&!holdLive.load(std::memory_order_relaxed))||inside==node){next();return;}
 auto gesture=current.load(std::memory_order_acquire);
 auto hold=holdPose.load(std::memory_order_acquire);
 const auto locate=[node](const auto& g){if(!g)return -1;
  const auto found=std::find(g->chain.begin(),g->chain.end(),node);
  return found==g->chain.end()?-1:static_cast<int>(found-g->chain.begin());
 };
 const int g=locate(gesture),h=locate(hold);
 if(g<0&&h<0){next();return;}
 const auto now=Clock::now();
 const float t=g<0?0.f:std::chrono::duration<float,std::milli>(now-gesture->start).count()/MotionMs(gesture->verb);
 const bool staged=g>=0&&t>0.f&&t<1.f;
 if(!staged&&h<0){next();return;}
 const auto base=node->local.rotate;
 M m{};
 for(std::size_t y=0;y<3;++y)for(std::size_t x=0;x<3;++x)m[y][x]=base.entry[y][x];
 // Every timed On/Off sample is right-arm-only. The steady left pose
 // is computed as before during the right cue, with no additive shake.
 M rotation=m;
 if(h>=0)rotation=PoseHeldCarry(m,*hold,h);
 else if(staged&&gesture->position==kHeldActionPosition)rotation=PoseHeldAction(m,*gesture,hold.get(),g,t);
 else if(staged&&gesture->position==kHeldArmPosition)
  rotation=OverlayHeldArm(m,g,gesture->verb,t,false);
 else if(staged)rotation=OverlayArm(m,gesture->position,gesture->verb,g,t);
 auto* prior=inside;
 inside=node;
 for(std::size_t y=0;y<3;++y)for(std::size_t x=0;x<3;++x)node->local.rotate.entry[y][x]=rotation[y][x];
 // Only the derived world pose is changed for this pass. The game keeps
 // ownership of the animation graph, including the walk/run base and the unused arm.
 next();
 node->local.rotate=base;
 inside=prior;
}
template<unsigned Index>
void Pass(RE::NiNode* node,RE::NiUpdateData& data,std::uint32_t flags){
 WithGesture(node,[&]{original[Index](node,data,flags);});
}
inline void World(RE::NiNode* node,RE::NiUpdateData* data){
 WithGesture(node,[&]{worldOriginal(node,data);});
}
inline bool Install(){
 if(installed)return true;
 // Caller has already gated Skyrim SE 1.5.97. These four indexes are
 // NiNode scene-update vfuncs in CommonLibSSE-NG 3.5.3.
 REL::Relocation<std::uintptr_t> table{RE::VTABLE_NiNode[0]};
 expectedNodeVTable=table.address();
 auto* entries=reinterpret_cast<const std::uintptr_t*>(expectedNodeVTable);
 if(!entries||!entries[0x2C]||!entries[0x2D]||!entries[0x2E]||!entries[0x30])return false;
 // Publish the entire previous chain before activating any thunk.
 original={reinterpret_cast<Update>(entries[0x2C]),reinterpret_cast<Update>(entries[0x2D]),reinterpret_cast<Update>(entries[0x2E])};
 worldOriginal=reinterpret_cast<WorldUpdate>(entries[0x30]);
 table.write_vfunc(0x2C,Pass<0>);
 table.write_vfunc(0x2D,Pass<1>);
 table.write_vfunc(0x2E,Pass<2>);
 table.write_vfunc(0x30,World);
 installed=true;return true;
}
inline void Cancel(){
 live.store(false,std::memory_order_release);
 current.store({},std::memory_order_release);
}
inline bool Active(){return live.load(std::memory_order_acquire);}
inline bool ResolveChain(Gesture& g){
 const auto& names=g.position==kHeldArmPosition?LeftArmNames:ArticulatedArm(g.position);
 auto* root=g.root;
 for(unsigned i=0;i<g.chain.size();++i){
  if(auto* object=root->GetObjectByName(RE::BSFixedString(names[i])))g.chain[i]=object->AsNode();
  // Do not assume a replacement node subclass dispatches the SE NiNode slots.
  if(!g.chain[i]||*reinterpret_cast<const std::uintptr_t*>(g.chain[i])!=expectedNodeVTable)return false;
 }
 return g.chain[0]!=g.chain[1]&&g.chain[1]!=g.chain[2]&&g.chain[0]!=g.chain[2];
}
inline void SetHold(RE::NiAVObject* root,bool enabled,RE::NiNode* shield=nullptr,
 const RE::NiPoint3* flameWorld=nullptr,bool wristOnly=false){
 if(!enabled||!installed||!root){
  holdLive.store(false,std::memory_order_release);
  holdPose.store({},std::memory_order_release);return;
 }
 auto currentHold=holdPose.load(std::memory_order_acquire);
 Gesture g{root,{},Clock::now(),kHeldArmPosition,MotionVerb::Ignite};
 if(!ResolveChain(g)){SetHold(nullptr,false);return;}
 g.wristOnly=wristOnly;
 if(shield&&shield!=g.chain[2]){
  auto down=heldpose::V{0,-1,0};
  for(unsigned depth=0;shield&&depth<12;++depth){
   if(shield==g.chain[2]){g.shieldDown=heldpose::UnitV(down);break;}
   down=heldpose::Apply(HeldMatrix(shield->local.rotate),down);
   shield=shield->parent;
  }
 }
 if(flameWorld){
  const auto& hw=g.chain[2]->world;
  if(hw.scale>.25f&&hw.scale<4.f){
   const auto v=heldpose::ToLocal(HeldMatrix(hw.rotate),HeldVector(*flameWorld-hw.translate))*(1.f/hw.scale);
   if(std::isfinite(heldpose::Len(v))&&heldpose::Len(v)<=40.f){g.flameLocal=v;g.hasFlame=true;}
  }
 }
 if(currentHold&&currentHold->root==root&&currentHold->chain==g.chain&&currentHold->wristOnly==g.wristOnly&&
    heldpose::Len(currentHold->shieldDown-g.shieldDown)<.0001f&&currentHold->hasFlame==g.hasFlame&&
    heldpose::Len(currentHold->flameLocal-g.flameLocal)<.25f)return;
 holdPose.store(std::make_shared<const Gesture>(g),std::memory_order_release);
 holdLive.store(true,std::memory_order_release);
}
inline bool Begin(RE::NiAVObject* root,int position,MotionVerb verb,Clock::time_point now){
 if(!installed||!root||Active())return false;
 Gesture g{root,{},now,position,verb};
 if(!ResolveChain(g))return false;
 current.store(std::make_shared<const Gesture>(g),std::memory_order_release);
 live.store(true,std::memory_order_release);
 return true;
}
inline void Maintain(RE::NiAVObject* root,bool safe,Clock::time_point now){
 auto g=current.load(std::memory_order_acquire);
 if(g&&(!safe||g->root!=root||now-g->start>=std::chrono::milliseconds(MotionMs(g->verb))))Cancel();
}
}
