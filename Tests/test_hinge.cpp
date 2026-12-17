#include <RE/Skyrim.h>
#include "HeldHinge.h"
#include <cassert>
#include <limits>
#include <iostream>
using namespace RE;
using namespace dwl;
int main(){
 auto spin=[](float a){
  Matrix r{};
  r.entry[0][0]=r.entry[1][1]=std::cos(a);
  r.entry[0][1]=-std::sin(a);r.entry[1][0]=std::sin(a);
  return r;
 };
 using namespace std::chrono;
 auto now=hinge::Clock::now();
 assert(!hinge::Update(nullptr,now));
 for(int pass=0;pass<250;++pass){
  NiNode grip,anchor,solver,pivot,other;
  BSGeometry mesh;
  mesh.name="DWL_NordSquare_NordBraid";
  anchor.name="DWL_Held_SMP_Anchor";
  solver.name=(pass%2)?"hdtSSEPhysics_AutoRename_Armor_beef1234 DWL_Held_SMP_Swing":"DWL_Held_SMP_Swing";
  pivot.name="hdtSSEPhysics_AutoRename_Armor_beef1234 DWL_Held_DisplayPivot";
  grip.AttachChild(&anchor,true);grip.AttachChild(&solver,true);
  assert(!hinge::Update(&grip,now));
  grip.AttachChild(&pivot,true);
  anchor.local.translate=pivot.local.translate={4,.10f,2};
  pivot.local.scale=.93f;
  for(int i=0;i<160;++i){
   now+=milliseconds(16);
   float a=.8f*std::sin(.052f*(i+1));
   anchor.world.rotate=spin(.3f);
   solver.world.rotate=anchor.world.rotate*spin(a);
   solver.world.translate={27,-9,13.f*std::sin(i*.22f)};
   const auto old=solver.world;
   assert(hinge::Update(&grip,now));
   assert(std::abs(pivot.local.rotate.entry[1][0]-std::sin(std::clamp(a,-.35f,.35f)))<.0001f);
   assert(pivot.local.translate.x==4&&pivot.local.translate.y==.10f&&pivot.local.translate.z==2&&pivot.local.scale==.93f);
   assert(solver.world.translate.z==old.translate.z&&solver.world.rotate.entry[1][0]==old.rotate.entry[1][0]);
   assert(grip.kids.size()==3&&pivot.kids.empty()&&anchor.kids.empty()&&solver.kids.empty());
   assert(mesh.parent==nullptr&&!mesh.culled);
   solver.world.rotate=anchor.world.rotate;
   const auto prev=pivot.local.rotate;
   assert(hinge::Update(&grip,now+milliseconds(1)));
   assert(pivot.local.rotate.entry[1][0]==prev.entry[1][0]);
  }
  now+=milliseconds(80);solver.world.rotate.entry[0][0]=std::numeric_limits<float>::quiet_NaN();
  assert(hinge::Update(&grip,now)&&pivot.local.rotate.entry[0][0]==1.f);
  other.name=solver.name;grip.AttachChild(&other,true);
  assert(!hinge::Update(&grip,now));
  grip.DetachChild(&other);grip.DetachChild(&solver);
  assert(!hinge::Update(&grip,now));
  grip.DetachChild(&pivot);grip.DetachChild(&anchor);
  assert(!hinge::Update(&grip,now));
 }
 std::cout<<"PASS 250 mock equipment cycles, 40000 poses, passive rotation only, duplicate/missing bones, malformed matrices and reset\n";
}
