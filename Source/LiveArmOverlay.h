#pragma once
#include <RE/Skyrim.h>
#include <REL/Relocation.h>
#include <atomic>
#include <chrono>
#include <memory>
#include "LanternArms.h"

namespace dwl::livearm {
using Clock=std::chrono::steady_clock;
struct Gesture {
 RE::NiAVObject* root{};
 std::array<RE::NiNode*,3> chain{};
 Clock::time_point start{};
 int position{};
 MotionVerb verb{};
};
inline std::atomic<std::shared_ptr<const Gesture>> current;
inline std::atomic_bool live{false};
inline std::uintptr_t expectedNodeVTable{};
inline std::atomic_bool installed{false};

using Update=void(*)(RE::NiNode*,RE::NiUpdateData&,std::uint32_t);
using WorldUpdate=void(*)(RE::NiNode*,RE::NiUpdateData*);
inline std::array<Update,3> original{};
inline WorldUpdate worldOriginal{};
inline thread_local RE::NiNode* inside{};

template<class Next>
void WithGesture(RE::NiNode* node,Next&& next){
 if(!live.load(std::memory_order_relaxed)||inside==node){next();return;}
 auto gesture=current.load(std::memory_order_acquire);
 if(!gesture){next();return;}
 const auto found=std::find(gesture->chain.begin(),gesture->chain.end(),node);
 if(found==gesture->chain.end()){next();return;}
 const auto now=Clock::now();
 const float t=std::chrono::duration<float,std::milli>(now-gesture->start).count()/MotionMs(gesture->verb);
 if(t<=0.f||t>=1.f){next();return;}
 const auto base=node->local.rotate;
 M m{};
 for(std::size_t y=0;y<3;++y)for(std::size_t x=0;x<3;++x)m[y][x]=base.entry[y][x];
 const auto rotation=OverlayArm(m,gesture->position,gesture->verb,found-gesture->chain.begin(),t);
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
inline bool Begin(RE::NiAVObject* root,int position,MotionVerb verb,Clock::time_point now){
 if(!installed||!root||Active())return false;
 Gesture g{root,{},now,position,verb};
 const auto& names=ArticulatedArm(position);
 for(unsigned i=0;i<g.chain.size();++i){
  if(auto* object=root->GetObjectByName(RE::BSFixedString(names[i])))g.chain[i]=object->AsNode();
  // Do not assume a replacement node subclass dispatches the SE NiNode slots.
  if(!g.chain[i]||*reinterpret_cast<const std::uintptr_t*>(g.chain[i])!=expectedNodeVTable)return false;
 }
 if(g.chain[0]==g.chain[1]||g.chain[1]==g.chain[2]||g.chain[0]==g.chain[2])return false;
 current.store(std::make_shared<const Gesture>(g),std::memory_order_release);
 live.store(true,std::memory_order_release);
 return true;
}
inline void Maintain(RE::NiAVObject* root,bool safe,Clock::time_point now){
 auto g=current.load(std::memory_order_acquire);
 if(g&&(!safe||g->root!=root||now-g->start>=std::chrono::milliseconds(MotionMs(g->verb))))Cancel();
}
}
