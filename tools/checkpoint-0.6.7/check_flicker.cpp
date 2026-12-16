#include "Flicker.h"
#include <cassert>
#include <iostream>
#include <limits>
int main(){
 assert(dwl::FlameFlickerFactor(std::numeric_limits<double>::quiet_NaN())==1);
 float lo=1,hi=1,step=0,prev=dwl::FlameFlickerFactor(0);
 for(int i=0;i<12000;i++){
  auto v=dwl::FlameFlickerFactor(i*.05);
  assert(v>=.81f&&v<=1.19f);
  lo=std::min(v,lo);hi=std::max(v,hi);step=std::max(step,std::abs(v-prev));prev=v;
 }
 assert(lo<.815f&&hi>1.185f&&step<.066f);
 std::cout<<"12000 samples 50 ms apart: min "<<lo<<", max "<<hi<<", max step "<<step<<"\n";
}
