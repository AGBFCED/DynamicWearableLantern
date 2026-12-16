#include "HeldPoseMath.h"
#include "HeldLantern.h"
#include <cassert>
#include <random>
#include <iostream>
using namespace dwl;
using namespace dwl::heldpose;
int main(){
 std::mt19937 r(17782);std::uniform_real_distribution<float> n(-42,42);
 for(int i=0;i<3600;i++){
  const V s{n(r),n(r),n(r)},t{n(r),n(r),n(r)};
  const float upper=16+std::abs(n(r))*.17f, lower=13+std::abs(n(r))*.18f;
  const auto p=ReachGoal(s,t,{.95f,.05f,-.5f},upper,lower);
  assert(std::abs(Len(p.upper)-upper)<.00015f);
  assert(std::abs(Len(p.lower)-lower)<.00015f);
 }
 const M identity{{{1,0,0},{0,1,0},{0,0,1}}};
 assert(Aim(identity,{1,0,0},{0,1,0},0)==identity);
 auto moved=Apply(Aim(identity,{1,0,0},{0,1,0},1),{1,0,0});
 assert(moved.y>.999f);
 assert((&ArticulatedArm(kHeldActionPosition)==&RightArmNames));
 assert(ArmEnvelope(0)==0 && ArmEnvelope(1)==0);
 std::cout<<"3600 reachable and clamped goals preserve arm segment lengths; timing neutral endpoints; held action uses right chain.\n";
}
