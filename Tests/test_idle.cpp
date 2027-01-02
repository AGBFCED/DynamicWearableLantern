#define DWL_HOST_TEST
#include "LiveArmOverlay.h"
#include <cassert>
#include <iostream>

using namespace dwl;
using namespace dwl::livearm;
using namespace std::chrono_literals;

namespace {
using Arm = std::array<RE::NiTransform,3>;
using PosePair = std::array<Arm,2>;
constexpr int left=0,right=1;
struct Idle {float bias,phase,shoulder,elbow;};
constexpr Idle neutral{0.f,10.4f,.9f,-1.12f},folded{.75f,10.4f,.9f,-1.12f};
// Opposite shoulder twist crosses the half-turn boundary on the reach.
constexpr Idle crossed{.75f,26.f,-1.04f,-1.36f};

RE::NiMatrix3 matrix(Q q){
 RE::NiMatrix3 result{};
 const auto m=ToM(q);
 for(int i=0;i<3;i++)for(int j=0;j<3;j++)result.entry[i][j]=m[i][j];
 return result;
}

void same(const Arm& a,const Arm& b,float eps=.0002f){
 for(int j=0;j<3;j++){
  const auto& x=a[j];
  const auto& y=b[j];
  assert(heldpose::Len(HeldVector(x.translate-y.translate))<eps*80.f);
  assert(x.scale==y.scale);
  for(int row=0;row<3;row++)for(int col=0;col<3;col++)
   assert(std::abs(x.rotate.entry[row][col]-y.rotate.entry[row][col])<eps);
 }
}

// Mirror the engine's parent-first update. Each next() sees the temporary
// local rotation and restores the original graph pose after its children.
void visit(RE::NiNode* n,Clock::time_point now){
 WithGesture(n,[&]{
  n->world=n->parent?n->parent->world*n->local:n->local;
  for(auto child:n->GetChildren())visit(child->AsNode(),now);
 },now);
}

struct Rig {
 RE::NiNode root,arms[2][3];
 RE::NiUpdateData data{};
 Rig(){
  root.local.translate={192,-123,35};
  root.local.rotate=matrix(HeldAxis(2,.67f));
  root.local.scale=1.07f;
  for(int side:{left,right})for(int j=0;j<3;j++){
   auto& n=arms[side][j];
   n.name=(side==left?LeftArmNames:RightArmNames)[j];
   n.local.translate=j?RE::NiPoint3{0,0,-21}:RE::NiPoint3{side==left?-14.f:14.f,0,100};
   (j?&arms[side][j-1]:&root)->AttachChild(&n,false);
  }
 }
 void idle(float x,bool torch,const Idle* pose=nullptr){
  for(int side:{left,right}){
   const float sign=side==left?-1.f:1.f;
   auto& a=arms[side];
   // Swing, twist and wrist roll all change independently. Keep the torch
   // contact point stationary for tests of the opposite arm's reach.
   a[0].local.rotate=matrix(HeldMul(HeldAxis(0,.42f*x),HeldAxis(1,sign*.63f*x)));
   a[1].local.rotate=matrix(HeldMul(HeldAxis(0,.82f*x),HeldAxis(2,sign*.74f*x)));
   a[2].local.rotate=matrix(HeldMul(HeldAxis(1,.59f*x),HeldAxis(2,sign*.46f*x)));
   if(torch&&side==left){
    a[0].local.rotate={};
    a[1].local.rotate=matrix(HeldAxis(0,1.57f));
   }else if(pose){
    const auto& q=kLanternKeys[side==left?2:0][0][0].joints;
    a[0].local.rotate=matrix(HeldMul(q[0],HeldMul(HeldAxis(1,sign*pose->shoulder*x),HeldAxis(2,sign*1.3f*x))));
    a[1].local.rotate=matrix(HeldMul(q[1],HeldAxis(0,pose->elbow*x)));
    a[2].local.rotate=matrix(HeldMul(q[2],HeldMul(HeldAxis(1,sign*.5f*x),HeldAxis(2,sign*.75f*x))));
   }
  }
  root.Update(data);
 }
 PosePair capture(bool local=false){
  PosePair p{};
  for(int side:{left,right})for(int j=0;j<3;j++){
   auto& n=arms[side][j];
   p[side][j]=local?n.local:n.world;
  }
  return p;
 }
 PosePair frame(Clock::time_point now,float x,bool torch,bool useLeft,bool useRight,bool endpoint=false){
  idle(x,torch);
  const auto before=capture(),graph=capture(true);
  // The preceding native pass can suppress one fallback. Start a fresh
  // pass with no observed writes before checking the manual update path.
  Pulse(&root,now);
  root.Update(data);
  Pulse(&root,now);
  const auto fallback=capture();
  root.Update(data);
  visit(&root,now);
  const auto native=capture(),after=capture(true);
  for(int s:{left,right}){
   same(graph[s],after[s],.000001f);
   same(native[s],fallback[s]);
   if(endpoint||!(s==left?useLeft:useRight))same(native[s],before[s],.000001f);
  }
  return native;
 }
};

// A slowly changing folded-arm idle used to produce a near-instantaneous
// forearm reversal. Compare physical rotations, not quaternion signs.
float sweep(Rig& rig,Clock::time_point start,int duration,bool torch){
 float worst=0;
 for(const auto& idle:{neutral,folded,crossed}){
  PosePair prev{};
  for(int frame=0;;frame++){
   const int ms=std::min(duration,frame*1000/60);
   const float x=idle.bias+.25f*std::cos(3.14159f*ms*.001f+idle.phase);
   rig.idle(x,torch,&idle);
   if(!frame){
    auto action=*current.load();
    CaptureEntry(action);
    current.store(std::make_shared<const Gesture>(action));
   }
   visit(&rig.root,start+std::chrono::milliseconds(ms));
   const auto pose=rig.capture();
   if(frame)for(int side:{left,right})for(int j=0;j<3;j++){
    const auto a=ToQ(HeldMatrix(prev[side][j].rotate));
    const auto b=ToQ(HeldMatrix(pose[side][j].rotate));
    const float dot=std::abs(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w);
    assert(std::isfinite(dot));
    const float degrees=114.59156f*std::acos(std::min(1.f,dot));
    worst=std::max(worst,degrees);
   }
   prev=pose;
   if(ms==duration)break;
  }
 }
 return worst;
}
}

int main(){
 Rig rig;
 const auto start=Clock::now();
 int checks=0;
 float worst=0,heldSwitch=0,heldUnequip=0;
 auto exercise=[&](int pos,MotionVerb verb,bool assist=false){
  const bool transfer=IsTransfer(verb);
  const bool torch=pos==kHeldActionPosition||pos==kQuickPosition;
  const bool useLeft=transfer||pos==2||pos==kHeldArmPosition;
  const bool useRight=transfer?assist&&pos!=2:!useLeft;
  const auto duration=std::chrono::milliseconds(MotionMs(verb));
  const auto contact=transfer?(assist?900ms:700ms):duration/2;
  const auto peak=verb==MotionVerb::Hang?duration-contact:contact;
  rig.idle(.37f,torch);
  SetHold(&rig.root,torch,nullptr,nullptr,true);
  if(transfer){
   Transfer t{verb==MotionVerb::Unhook?0:kLanternKinds,pos,0,false};
   const auto socket=rig.root.world*RE::NiPoint3{pos==2?-12.f:12.f,pos==0?-9.f:7.f,65};
   assert(BeginTransfer(&rig.root,t,start,socket,assist));
  }else assert(Begin(&rig.root,pos,verb,start));
  rig.frame(start,-.38f,torch,useLeft,useRight,true);
  for(auto sample:{140ms,peak}){
   const auto middle=rig.frame(start+sample,0.f,torch,useLeft,useRight);
   for(float idle:{-1.f,-.61f,.3f,.76f,1.f}){
    const auto active=rig.frame(start+sample,idle,torch,useLeft,useRight);
    if(useLeft)same(middle[left],active[left]);
    if(useRight)same(middle[right],active[right]);
    ++checks;
   }
  }
  rig.frame(start+duration,.72f,torch,useLeft,useRight,true);
  const auto step=sweep(rig,start,MotionMs(verb),torch);
  if(pos==kHeldArmPosition&&verb==MotionVerb::Unequip)heldUnequip=step;
  if(torch)heldSwitch=std::max(heldSwitch,step);
  worst=std::max(worst,step);
  Cancel();
  SetHold(nullptr,false);
 };
 for(int pos=0;pos<3;pos++){
  for(auto v:{MotionVerb::Equip,MotionVerb::Unequip,MotionVerb::Ignite,MotionVerb::Snuff})exercise(pos,v);
  for(auto v:{MotionVerb::Unhook,MotionVerb::Hang}){
   exercise(pos,v,false);
   if(pos!=2)exercise(pos,v,true);
  }
 }
 for(auto v:{MotionVerb::Ignite,MotionVerb::Snuff}){
  exercise(kHeldActionPosition,v);
  exercise(kQuickPosition,v);
 }
 for(auto v:{MotionVerb::Equip,MotionVerb::Unequip})exercise(kHeldArmPosition,v);
 // The idle loop never belongs to DWL. Cancel midway and issue another
 // pass immediately, including when a native torch stance is active.
 for(bool torch:{false,true}){
  SetHold(&rig.root,torch,nullptr,nullptr,true);
  assert(Begin(&rig.root,torch?kHeldActionPosition:1,MotionVerb::Ignite,start));
  visit(&rig.root,start+500ms);
  Cancel();
  rig.frame(start+501ms,-.71f,torch,false,false,true);
  SetHold(nullptr,false);
 }
 std::cout<<"Largest world rotation step at 60 FPS (degrees): held switch "<<heldSwitch
          <<", held unequip "<<heldUnequip<<", all gestures "<<worst<<std::endl;
 assert(worst<35.f);
 std::cout<<"PASS "<<checks<<" idle changes on approach and at contact, parent-first and fallback passes, inactive arms and graph restoration\n";
}
