#include "HeldPoseMath.h"
#include <random>
#include <cassert>
#include <iostream>
using namespace dwl;using namespace dwl::heldpose;
int main(){
 std::mt19937 rng(704);
 std::uniform_real_distribution<float> unit{-1,1}, scale{.4f,2.2f}, pos{-1000.f,1000.f};
 float maxError=0;
 for(int i=0;i<10000;++i){
  const auto parent=ToM(Unit({unit(rng),unit(rng),unit(rng),unit(rng)}));
  const V origin{pos(rng),pos(rng),pos(rng)},palm=origin+V{unit(rng)*36,unit(rng)*36,unit(rng)*36};
  const float ps=scale(rng),gs=scale(rng);
  const V right{unit(rng)+.02f,unit(rng)+.04f,unit(rng)};
  const auto q=FitCrown(origin,parent,ps,gs,palm,right);
  assert(q.valid);
  const auto world=origin+Apply(parent,(q.translation+Apply(q.rotation,V{4,3.4f,2}*gs))*ps);
  maxError=std::max(maxError,Len(world-palm));
  assert(Len(Apply(parent,Apply(q.rotation,V{0,-1,0}))-V{0,0,-1})<5e-5f);
 }
 assert(maxError<.001f);std::cout<<"PASS 10000 pose fits; crown distance error "<<maxError<<" units.\n";
}
