#include "HeldPoseMath.h"
#include <cassert>
#include <iostream>
#include <numbers>
using namespace dwl;using namespace dwl::heldpose;
int main(){
 assert(!ClearTorso({4,0,0},{-1,0,0},0,1));
 assert(ClearTorso({4,0,0},{-1,3,0},0,1));
 assert(ClearTorso({4,0,0},{4,0,-4},0,1));
 assert(!ClearTorso({-1,1,4},{-2,0,-4},0,1));
 static const M identity{{{1,0,0},{0,1,0},{0,0,1}}};
 int directions=0,total=0,applied=0,near=0;
 for(int pitch=-100;pitch<=100;pitch+=5){
  const float angle=pitch*std::numbers::pi_v<float>/180.f;
  V down{0,std::sin(angle),-std::cos(angle)};
  const auto result=Aim(identity,down,{0,0,-1},1.f);
  assert(Len(Apply(result,down)-V{0,0,-1})<.0001f);++directions;
 }
 for(float a:{16.f,21.f,26.f})for(float b:{16.f,21.f,26.f})
 for(float x:{-35.f,-26.f,-17.f})for(float y:{-6.f,4.f,15.f,26.f,36.f})
 for(float z:{-16.f,-6.f,6.f})for(int phase=0;phase<=20;++phase)for(bool snuff:{false,true}){
  const V s{14,0,0},l{-14,0,0},flame{x,y,z}; const auto q=FrontRoute(s,l,flame,a,b,phase/20.f,snuff);
  ++total; if(Len(q.bones.upper)<1.f)continue;
  const V e=s+q.bones.upper,w=e+q.bones.lower;
  assert(ClearTorso(s,e,q.side,q.front)&&ClearTorso(e,w,q.side,q.front));
  assert(std::abs(Len(q.bones.upper)-a)<.001f&&std::abs(Len(q.bones.lower)-b)<.001f);
  assert(std::isfinite(w.x)&&std::isfinite(w.y)&&std::isfinite(w.z));
  ++applied;if(phase==10&&w.x<0)++near;
 }
 assert(applied>total/2&&near>25);
 std::cout<<"PASS "<<total<<" synthetic right-arm samples, "<<applied<<" admissible, "<<near<<" cross-body front reaches; "<<directions<<" wrist gravity directions\n";
}
