#pragma once
#include <RE/Skyrim.h>
#ifndef DWL_HOST_TEST
#include <REL/Relocation.h>
#endif
#include <atomic>
#include <chrono>
#include <memory>
#include "LanternArms.h"
#include "ArmAccess.h"
#include "HeldLantern.h"
#include "HeldMotion.h"
#include "HeldPoseMath.h"
#include "HeldHinge.h"
#include "Transfer.h"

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
 std::array<RE::NiNode*,3> assist{};
 heldpose::V clip{};
 int mount=0;
 // Capture just the participating arm rotations, never an idle clip,
 // skeleton transform, or persistent change to the animation graph.
 std::array<M,3> entry{},assistEntry{};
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
inline thread_local bool manualPass=false;
inline std::atomic_bool fallbackHold{false};
inline std::atomic_uint64_t poseWrites{0},carryWrites{0},assistWrites{0};


inline M HeldMatrix(const RE::NiMatrix3& r){
 M m{};for(unsigned y=0;y<3;++y)for(unsigned x=0;x<3;++x)m[y][x]=r.entry[y][x];return m;
}
inline void CaptureEntry(Gesture& g){
 for(unsigned j=0;j<3;++j){
  g.entry[j]=HeldMatrix(g.chain[j]->local.rotate);
  if(g.assist[j])g.assistEntry[j]=HeldMatrix(g.assist[j]->local.rotate);
 }
}
// Switch from the frozen start pose to the current graph only while
// the gesture owns the full chain. Both bases then have zero influence.
// A paired handoff reaches that plateau later when taking than hanging.
inline bool Entering(const Gesture& g,float t){
 if(!IsTransfer(g.verb))return t<.5f;
 return t*MotionMs(g.verb)<(g.verb==MotionVerb::Unhook?900.f:550.f);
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
// In Pulse all three locals are staged before Update runs. The parent's
// world rotation still belongs to the preceding idle in this case. Compose
// the staged chain, including any intermediate twist nodes, without writing
// cached world transforms. Ordinary engine passes use the fresh parent.
inline thread_local bool staging=false;
inline RE::NiTransform ParentFrame(RE::NiNode* shoulder,RE::NiNode* node){
 if(!staging||!shoulder||node==shoulder)return node->parent->world;
 auto* p=node->parent;
 auto chain=p->local;
 for(unsigned depth=0;depth<12;++depth){
  if(p==shoulder&&p->parent)return p->parent->world*chain;
  p=p->parent;
  if(!p)break;
  chain=p->local*chain;
 }
 return node->parent->world;
}
inline M PoseHeldCarry(const M& base,const Gesture& hold,int joint,float age,float lift){
 using namespace heldpose;
 if(joint<0||joint>2)return base;
 auto* node=hold.chain[joint];
 if(!node||!node->parent||!hold.root)return base;
 const auto root=HeldMatrix(hold.root->world.rotate);
 const auto parent=HeldMatrix(node->parent->world.rotate);
 if(hold.wristOnly)return base; // The game supplies the entire torch stance.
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
 const auto frame=ParentFrame(shoulder,node);
 const auto parent=HeldMatrix(frame.rotate);
 const auto from=HeldVector(shoulder->parent->world*shoulder->local.translate);
 const auto scale=std::abs(action.root->world.scale);
 if(!(scale>.25f&&scale<4.f))return base;
 if(joint==2){
  const float angle=WristTurn(t,action.verb==MotionVerb::Snuff)*(action.position==kQuickPosition?.70f:1.f);
  return BlendArm(base,ToM(HeldMul(ArmRest(false,2),HeldAxis(1,angle))),SwitchEnvelope(t),ArmRest(false,2));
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
 // FrontRoute clamps the entire upper/lower IK solution to the safe
 // side of the torso. Blend the final solution once, without snapping
 // either joint back to a crossed idle on the way in or out.
 return ArmAim(base,false,joint,limb,ToLocal(parent,inWorld(dir)),SwitchEnvelope(t));
}

inline transferpose::Sample TransferSample(const Gesture& g,Clock::time_point now){
 return transferpose::Route(g.verb==MotionVerb::Unhook,g.mount,std::chrono::duration<float>(now-g.start).count(),g.clip,g.assist[0]!=nullptr);
}
inline M PoseTransfer(const M& base,const Gesture& g,bool left,int j,Clock::time_point now){
 using namespace heldpose;
 const auto& nodes=left?g.chain:g.assist;
 auto* n=nodes[j];
 if(!n||!n->parent||!g.root||!nodes[0]||!nodes[0]->parent)return base;
 const auto& root=g.root->world;
 if(!(root.scale>.25f&&root.scale<4.f))return base;
 const auto origin=HeldVector(nodes[0]->parent->world*nodes[0]->local.translate);
 const auto basis=HeldMatrix(root.rotate);
 const auto shoulder=ToLocal(basis,origin-HeldVector(root.translate))*(1.f/root.scale);
 return transferpose::Joint(base,j,left,g.verb==MotionVerb::Unhook,TransferSample(g,now),
  shoulder,j==2?V{}:HeldSegment(n,nodes[j+1]),Len(HeldSegment(nodes[0],nodes[1])),
  Len(HeldSegment(nodes[1],nodes[2])),basis,HeldMatrix(ParentFrame(nodes[0],n).rotate));
}
inline bool ApplyPalmGrip(RE::NiNode* grip,const Gesture& hold,const Gesture* motion){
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
 auto palm=HeldVector(hw.translate)+Apply(h,contact*hw.scale)-V{0,0,.55f*hw.scale};
 if(motion&&IsTransfer(motion->verb)&&motion->root==hold.root){
  const auto path=TransferSample(*motion,Clock::now());
  const auto& root=hold.root->world;
  const auto target=HeldVector(root.translate)+Apply(HeldMatrix(root.rotate),path.grip*root.scale);
  if(Len(target-palm)<75.f)palm=palm+(target-palm)*path.guide;
 }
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
void WithGesture(RE::NiNode* node,Next&& next,Clock::time_point now={}){
 if(manualPass||(!live.load(std::memory_order_relaxed)&&!holdLive.load(std::memory_order_relaxed))||inside==node){next();return;}
 auto gesture=current.load(std::memory_order_acquire);
 auto hold=holdPose.load(std::memory_order_acquire);
 if(hold&&hold->grip==node){
  const auto base=node->local;
  auto* prior=inside;inside=node;
  // This is the regular animation pass on the verified left-hand grip.
  // Capture the completed SMP pose before the engine refreshes its children.
  hinge::Update(node);
  ApplyPalmGrip(node,*hold,gesture.get());
  next();
  node->local=base;inside=prior;
  return;
 }
 const auto locate=[node](const auto& g){if(!g)return -1;
  const auto found=std::find(g->chain.begin(),g->chain.end(),node);
  return found==g->chain.end()?-1:static_cast<int>(found-g->chain.begin());
 };
 int g=locate(gesture);
 const int h=locate(hold);
 const bool left=g>=0;
 if(!left&&gesture&&IsTransfer(gesture->verb)){
  const auto& other=gesture->assist;
  for(int j=0;j<3;++j)if(other[j]==node)g=j;
 }
 if(g<0&&h<0){next();return;}
 if(now==Clock::time_point{})now=Clock::now();
 const float t=g<0?0.f:std::chrono::duration<float,std::milli>(now-gesture->start).count()/MotionMs(gesture->verb);
 const bool staged=g>=0&&t>0.f&&t<1.f;
 if(!staged&&(h<0||hold->wristOnly)){next();return;}
 if(staged&&g==0){if(left)++poseWrites;else ++assistWrites;}
 if(h==0)++carryWrites;
 const auto base=node->local.rotate;
 M m{};
 for(std::size_t y=0;y<3;++y)for(std::size_t x=0;x<3;++x)m[y][x]=base.entry[y][x];
 if(staged&&Entering(*gesture,t))m=(left?gesture->entry:gesture->assistEntry)[g];
 M rotation=m;
 if(h>=0){
  // Hold the lantern steadily in the left hand for both right-hand gestures.
  const float age=std::chrono::duration<float>(now-hold->start).count();
  rotation=PoseHeldCarry(m,*hold,h,age,0.f);
 }
 if(staged&&IsTransfer(gesture->verb))rotation=PoseTransfer(rotation,*gesture,left,g,now);
 else if(staged&&(gesture->position==kHeldActionPosition||gesture->position==kQuickPosition))rotation=PoseHeldAction(m,*gesture,hold.get(),g,t);
 else if(staged&&gesture->position==kHeldArmPosition)
  rotation=OverlayHeldArm(rotation,g,gesture->verb,t);
 else if(staged&&h<0)rotation=BeltPose(m,gesture->position,gesture->verb,g,t);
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
#ifndef DWL_HOST_TEST
inline bool Install(){
 if(installed)return true;
 // Caller has gated SE 1.5.97 or AE 1.6.1170. These four indexes are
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
#endif
inline void Cancel(){
 live.store(false,std::memory_order_release);
 current.store({},std::memory_order_release);
}
inline bool Active(){return live.load(std::memory_order_acquire);}
inline bool ResolveChain(Gesture& g){
 const bool left=g.position==kHeldArmPosition||g.position==kTransferPosition;
 const auto& names=left?LeftArmNames:ArticulatedArm(g.position);
 auto* root=g.root;
 for(unsigned i=0;i<g.chain.size();++i){
  g.chain[i]=nullptr;
  if(auto* object=root->GetObjectByName(RE::BSFixedString(names[i])))g.chain[i]=object->AsNode();
  // Derived arm nodes can use the explicit subtree update below.
  if(!g.chain[i]||!g.chain[i]->parent)return false;
 }
 return g.chain[0]!=g.chain[1]&&g.chain[1]!=g.chain[2]&&g.chain[0]!=g.chain[2];
}
inline void SetHold(RE::NiAVObject* root,bool enabled,RE::NiNode* shield=nullptr,
 const RE::NiPoint3* flameWorld=nullptr,bool wristOnly=false,RE::NiNode* grip=nullptr){
 if(!enabled||!root){
  fallbackHold=false;
  holdLive.store(false,std::memory_order_release);
  holdPose.store({},std::memory_order_release);return;
 }
 auto currentHold=holdPose.load(std::memory_order_acquire);
 Gesture g{root,{},Clock::now(),kHeldArmPosition,MotionVerb::Ignite};
 if(!ResolveChain(g)){SetHold(nullptr,false);return;}
 g.wristOnly=wristOnly;
 if(currentHold&&currentHold->root==root&&currentHold->chain==g.chain&&currentHold->wristOnly==wristOnly)
  g.start=currentHold->start; // Socket samples change often while walking. Never restart the lift every frame.
 if(grip&&grip->parent){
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
inline void RefreshSocket(RE::NiAVObject* root,RE::NiPoint3 socket,bool allowAssist){
 auto old=current.load(std::memory_order_acquire);
 if(!old||!root||old->root!=root||!IsTransfer(old->verb))return;
 const auto& w=root->world;
 if(!(w.scale>.25f&&w.scale<4.f))return;
 const auto clip=heldpose::ToLocal(HeldMatrix(w.rotate),HeldVector(socket)-HeldVector(w.translate))*(1.f/w.scale);
 const float delta=heldpose::Len(clip-old->clip);
 if(!(delta<20.f&&heldpose::Len(clip)<180.f))return;
 if(delta<.02f&&(allowAssist||!old->assist[0]))return;
 auto g=*old;
 g.clip=clip;
 if(!allowAssist)g.assist={};
 current.compare_exchange_strong(old,std::make_shared<const Gesture>(g));
}
inline bool BeginTransfer(RE::NiAVObject* root,const Transfer& move,Clock::time_point start,RE::NiPoint3 socket,bool allowAssist=true){
 if(!root||!move.active()||Active())return false;
 Gesture g{root,{},start,kTransferPosition,move.verb()};
 if(!ResolveChain(g))return false;
 if(allowAssist&&move.position!=2){
  Gesture right{root,{},start,move.position,move.verb()};
  if(ResolveChain(right))g.assist=right.chain;
 }
 const auto& w=root->world;
 if(!(w.scale>.25f&&w.scale<4.f))return false;
 g.clip=heldpose::ToLocal(HeldMatrix(w.rotate),HeldVector(socket)-HeldVector(w.translate))*(1.f/w.scale);
 if(!(heldpose::Len(g.clip)<180.f))return false;
 g.mount=move.position;
 CaptureEntry(g);
 current.store(std::make_shared<const Gesture>(g),std::memory_order_release);
 live.store(true,std::memory_order_release);
 return true;
}
inline bool Begin(RE::NiAVObject* root,int position,MotionVerb verb,Clock::time_point now){
 if(!root||Active())return false;
 Gesture g{root,{},now,position,verb};
 if(!ResolveChain(g))return false;
 CaptureEntry(g);
 current.store(std::make_shared<const Gesture>(g),std::memory_order_release);
 live.store(true,std::memory_order_release);
 return true;
}
inline bool LightGesture(MotionVerb verb){return verb==MotionVerb::Ignite||verb==MotionVerb::Snuff;}
inline void Maintain(RE::NiAVObject* root,ArmAccess access,Clock::time_point now){
 auto g=current.load(std::memory_order_acquire);
 if(!g)return;
 const bool allowed=LightGesture(g->verb)?access.Cue(g->position):access.Allows(g->position);
 if(!allowed||g->root!=root||now-g->start>=std::chrono::milliseconds(MotionMs(g->verb))){Cancel();return;}
 // Resolve the live chain after a skeleton rebuild before any direct update.
 auto checked=*g;
 if(!ResolveChain(checked)||checked.chain!=g->chain){Cancel();return;}
 if(IsTransfer(g->verb)&&g->assist[0]){
  checked.position=g->mount;
  if(!ResolveChain(checked)||checked.chain!=g->assist){Cancel();return;}
 }
}
// Certain skeletons override the NiNode update slots. When no gesture reaches
// those hooks, evaluate the same three local transforms on the game thread.
// Restore every local on return. The next Havok pass owns the underlying pose.
inline void Pulse(RE::NiAVObject* root,Clock::time_point now=Clock::now()){
 auto motion=current.load();
 auto hold=holdPose.load();
 if(!root||(!motion&&!hold))return;
 // Track both arms separately. A successful right-arm pass does not prove
 // that the left hand was updated, especially once a transfer has ended.
 static std::uint64_t mainCount=0,leftCount=0,rightCount=0;
 auto update=[&](const Gesture& source,int position,const auto& nodes){
  if(source.root!=root||!nodes[0]||!nodes[1]||!nodes[2])return;
  auto probe=source;probe.position=position;
  if(!ResolveChain(probe)||probe.chain!=nodes)return;
  const auto prior=staging;
  staging=true;
  WithGesture(nodes[0],[&]{WithGesture(nodes[1],[&]{WithGesture(nodes[2],[&]{
   manualPass=true;
   RE::NiUpdateData data{};
   nodes[0]->Update(data);
   manualPass=false;
  },now);},now);},now);
  staging=prior;
 };
 // When both chains need fallback, the switching hand must see the
 // current lantern position. A shared carry/gesture chain is updated once.
 const bool needsCarry=hold&&!hold->wristOnly&&hold->root==root&&carryWrites.load()==leftCount;
 fallbackHold.store(needsCarry,std::memory_order_release);
 if(needsCarry)update(*hold,kHeldArmPosition,hold->chain);
 if(motion&&motion->root==root){
  if(poseWrites.load()==mainCount)update(*motion,motion->position,motion->chain);
  if(IsTransfer(motion->verb)&&motion->assist[0]&&assistWrites.load()==rightCount)
   update(*motion,motion->mount,motion->assist);
 }
 mainCount=poseWrites.load();leftCount=carryWrites.load();rightCount=assistWrites.load();
}
}
