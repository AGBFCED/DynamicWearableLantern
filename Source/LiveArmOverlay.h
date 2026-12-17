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
#include "HeldHinge.h"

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
 RE::NiNode* grip{};
 std::array<RE::NiNode*,7> finger{};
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
inline M PoseHeldCarry(const M& base,const Gesture& hold,int joint,float age,float lift){
 using namespace heldpose;
 if(joint<0||joint>2)return base;
 auto* node=hold.chain[joint];
 if(!node||!node->parent||!hold.root)return base;
 const auto root=HeldMatrix(hold.root->world.rotate);
 const auto parent=HeldMatrix(node->parent->world.rotate);
 if(hold.wristOnly)return base; // While drawn only the verified DWL Grip node may move.
 if(joint==2){
  if(hold.grip){
   // Gradually align the real knuckle line to the bar, with a limited wrist correction.
   const V span=HeldSegment(node,hold.finger[2])-HeldSegment(node,hold.finger[0]);
   V level=Apply(parent,Apply(base,span));
   if(Len(level)<.8f)return base;
   level.z=std::clamp(level.z,-.28f*Len(span),.28f*Len(span));
   const float amount=.46f*SmoothGesture((age-.08f)/.53f);
   return Aim(base,span,ToLocal(parent,level),amount);
  }
  const auto down=ToLocal(parent,V{0,0,-1});
  if(Dot(hold.shieldDown,hold.shieldDown)<.5f||Dot(UnitV(Apply(base,hold.shieldDown)),UnitV(down))<-.34f)return base;
  return Aim(base,hold.shieldDown,down,1.f);
 }
 const float rise=SmoothGesture((age-(joint?.055f:0.f))/(joint?.54f:.47f));
 const float settle=SmoothGesture((age-.36f)/.24f)*SmoothGesture((.93f-age)/.33f);
 const V axis=CarryAxis(joint,lift,settle);
 return Aim(base,HeldSegment(node,hold.chain[joint+1]),ToLocal(parent,Apply(root,axis)),
            rise*(joint?.915f:.86f));
}
inline M PoseHeldAction(const M& base,const Gesture& action,const Gesture* hold,int joint,float t){
 using namespace heldpose;
 if(joint<0||joint>2||!hold||hold->root!=action.root)return base;
 auto* node=action.chain[joint];
 auto* shoulder=action.chain[0];
 if(!node||!node->parent||!shoulder||!shoulder->parent||!action.root)return base;
 const auto sceneBasis=HeldMatrix(action.root->world.rotate);
 const auto parent=HeldMatrix(node->parent->world.rotate);
 const auto from=HeldVector(shoulder->parent->world*shoulder->local.translate);
 const auto scale=std::abs(action.root->world.scale);
 if(!(scale>.25f&&scale<4.f))return base;
 if(joint==2){
  const float angle=WristTurn(t,action.verb==MotionVerb::Snuff);
  return ToM(HeldMul(ToQ(base),HeldAxis(1,angle)));
 }
 const float a=Len(HeldSegment(action.chain[0],action.chain[1]))*scale;
 const float b=Len(HeldSegment(action.chain[1],action.chain[2]))*scale;
 if(!hold->chain[0]||!hold->chain[0]->parent||!hold->chain[2])return base;
 const auto leftWorld=HeldVector(hold->chain[0]->parent->world*hold->chain[0]->local.translate);
 const auto up=UnitV(Apply(sceneBasis,V{0,0,1}));
 const auto across=from-leftWorld;
 const auto right=UnitV(across-up*Dot(across,up));
 const auto front=UnitV(Cross(up,right));
 if(Dot(right,right)<.5f||Dot(front,Apply(sceneBasis,V{0,1,0}))<.35f)return base;
 const auto orientation=[&](V w){return V{Dot(w,right),Dot(w,front),Dot(w,up)};};
 const auto local=[&](V w){return orientation(w-from);};
 const auto inWorld=[&](V v){return right*v.x+front*v.y+up*v.z;};
 const auto left=local(leftWorld);
 const auto* hand=hold->chain[2];
 const auto& hw=hand->world;
 const auto flame=hold->hasFlame?local(HeldVector(hw.translate)+Apply(HeldMatrix(hw.rotate),hold->flameLocal*hw.scale)):
  local(HeldVector(hw.translate))+V{0,3.f,-8.f}*scale;
 const auto route=FrontRoute(local(from),left,flame,a,b,t,action.verb==MotionVerb::Snuff);
 const auto dir=joint==0?route.bones.upper:route.bones.lower;
 if(Len(dir)<1.f)return base;
 const auto limb=HeldSegment(node,action.chain[joint+1]);
 const auto rot=Aim(base,limb,ToLocal(parent,inWorld(dir)),SwitchEnvelope(t)*.948f);
 const auto start=local(HeldVector(node->parent->world*node->local.translate));
 const auto end=start+orientation(Apply(parent,Apply(rot,limb*std::abs(node->parent->world.scale*node->local.scale))));
 if(ClearTorso(start,end,route.side,route.front))return rot;
 const auto baseEnd=start+orientation(Apply(parent,Apply(base,limb*std::abs(node->parent->world.scale*node->local.scale))));
 if(!ClearTorso(start,baseEnd,route.side,route.front))return base;
 // Where this joint's blend hits the chest, approach the safe boundary
 // smoothly instead of snapping directly to the live pose.
 float lo=0.f,hi=1.f;M best=base;
 for(unsigned i=0;i<7;++i){
  const float weight=(lo+hi)*.5f;
  const auto trial=ToM(Nlerp(ToQ(base),ToQ(rot),weight));
  const auto trialEnd=start+orientation(Apply(parent,Apply(trial,limb*std::abs(node->parent->world.scale*node->local.scale))));
  if(ClearTorso(start,trialEnd,route.side,route.front)){best=trial;lo=weight;}else hi=weight;
 }
 return best;
}

inline bool ApplyPalmGrip(RE::NiNode* grip,const Gesture& hold){
 using namespace heldpose;
 auto* hand=hold.chain[2];
 if(!grip||!grip->parent||!hand||!hand->parent||!hold.root)return false;
 const auto hw=grip->parent==hand?hand->world:hand->parent->world*hand->local;
 const auto& pw=grip->parent->world;
 const float scale=grip->local.scale;
 if(!(hw.scale>.25f&&hw.scale<4.f&&pw.scale>.25f&&pw.scale<4.f&&scale>.25f&&scale<4.f))return false;
 const auto i0=HeldSegment(hand,hold.finger[0]),i1=HeldSegment(hand,hold.finger[1]);
 const auto p0=HeldSegment(hand,hold.finger[2]),p1=HeldSegment(hand,hold.finger[3]);
 const auto usable=[](V v){const float n=Len(v);return n>1.f&&n<20.f;};
 if(!usable(i0)||!usable(i1)||!usable(p0)||!usable(p1)||Len(i0-p0)<.4f)return false;
 const auto index=i0+(i1-i0)*.48f,pinky=p0+(p1-p0)*.48f;
 const auto h=HeldMatrix(hw.rotate),p=HeldMatrix(pw.rotate);
 V contact=index+(pinky-index)*.405f;
 const auto tip=HeldSegment(hand,hold.finger[4]),thumb0=HeldSegment(hand,hold.finger[5]),thumb1=HeldSegment(hand,hold.finger[6]);
 if(usable(tip)&&usable(thumb0)&&usable(thumb1)){
  const auto pinch=FindPinch(i1,tip,thumb0,thumb1);
  const float handWidth=Len(i0-p0);
  if(pinch.gap>=handWidth*.16f&&pinch.gap<=handWidth*.85f&&Len(pinch.point-index)<handWidth*.9f)
   {
    const float blend=.32f*SmoothGesture((pinch.gap/handWidth-.16f)/.15f)
     *SmoothGesture((.85f-pinch.gap/handWidth)/.15f)
     *SmoothGesture((.9f-Len(pinch.point-index)/handWidth)/.18f);
    contact=contact+(pinch.point-contact)*blend;
   }
 }
 const auto palm=HeldVector(hw.translate)+Apply(h,contact*hw.scale)-V{0,0,.55f*hw.scale};
 auto crossbar=Apply(h,pinky-index);crossbar.z=0;
 if(Len(crossbar)<.4f){crossbar=Apply(HeldMatrix(hold.root->world.rotate),V{1,0,0});crossbar.z=0;}
 const auto anchored=FitCrown(HeldVector(pw.translate),p,pw.scale,scale,palm,crossbar);
 if(!anchored.valid||!(Len(anchored.translation-HeldVector(grip->local.translate))<65.f))return false;
 for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col)
  grip->local.rotate.entry[row][col]=anchored.rotation[row][col];
 grip->local.translate=RE::NiPoint3{anchored.translation.x,anchored.translation.y,anchored.translation.z};
 return true;
}

template<class Next>
void WithGesture(RE::NiNode* node,Next&& next){
 if((!live.load(std::memory_order_relaxed)&&!holdLive.load(std::memory_order_relaxed))||inside==node){next();return;}
 auto gesture=current.load(std::memory_order_acquire);
 auto hold=holdPose.load(std::memory_order_acquire);
 if(hold&&hold->grip==node){
  const auto base=node->local;
  auto* prior=inside;inside=node;
  // This is the regular animation pass on the verified left-hand grip.
  // Capture the completed SMP pose before the engine refreshes its children.
  hinge::Update(node);
  ApplyPalmGrip(node,*hold);
  next();
  node->local=base;inside=prior;
  return;
 }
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
 M rotation=m;
 if(h>=0){
  // Left arm anticipates the toggle, supports the case, then settles as the right arm returns.
  const float age=std::chrono::duration<float>(now-hold->start).count();
  const bool switching=gesture&&gesture->root==hold->root&&gesture->position==kHeldActionPosition;
  const float phase=switching?std::chrono::duration<float,std::milli>(now-gesture->start).count()/MotionMs(gesture->verb):0.f;
  rotation=PoseHeldCarry(m,*hold,h,age,heldpose::CarryLift(phase));
 }
 else if(staged&&gesture->position==kHeldActionPosition)rotation=PoseHeldAction(m,*gesture,hold.get(),g,t);
 else if(staged&&gesture->position==kHeldArmPosition)
  rotation=OverlayHeldArm(m,g,gesture->verb,t,false);
 else if(staged){
  if(gesture->verb==MotionVerb::Ignite||gesture->verb==MotionVerb::Snuff)
   rotation=ToM(Nlerp(ToQ(m),SampleArm(gesture->position,gesture->verb,g,t),SwitchEnvelope(t)*.68f));
  else rotation=OverlayArm(m,gesture->position,gesture->verb,g,t);
 }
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
 const RE::NiPoint3* flameWorld=nullptr,bool wristOnly=false,RE::NiNode* grip=nullptr){
 if(!enabled||!installed||!root){
  holdLive.store(false,std::memory_order_release);
  holdPose.store({},std::memory_order_release);return;
 }
 auto currentHold=holdPose.load(std::memory_order_acquire);
 Gesture g{root,{},Clock::now(),kHeldArmPosition,MotionVerb::Ignite};
 if(!ResolveChain(g)){SetHold(nullptr,false);return;}
 g.wristOnly=wristOnly;
 if(currentHold&&currentHold->root==root&&currentHold->chain==g.chain&&currentHold->wristOnly==wristOnly)
  g.start=currentHold->start; // Socket samples change often while walking. Never restart the lift every frame.
 if(grip&&grip->parent&&*reinterpret_cast<const std::uintptr_t*>(grip)==expectedNodeVTable){
  constexpr const char* names[]={"NPC L Finger10 [LF10]","NPC L Finger11 [LF11]","NPC L Finger40 [LF40]","NPC L Finger41 [LF41]","NPC L Finger12 [LF12]","NPC L Finger01 [LF01]","NPC L Finger02 [LF02]"};
  for(unsigned i=0;i<std::size(names);++i){
   if(auto* f=root->GetObjectByName(RE::BSFixedString(names[i])))g.finger[i]=f->AsNode();
  }
  if(std::all_of(g.finger.begin(),g.finger.begin()+4,[](auto* n){return n!=nullptr;}))g.grip=grip;
 }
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
 if(currentHold&&currentHold->root==root&&currentHold->chain==g.chain&&currentHold->wristOnly==g.wristOnly&&currentHold->grip==g.grip&&currentHold->finger==g.finger&&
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
