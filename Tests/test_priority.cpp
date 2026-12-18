#include "CarryRequest.h"
#include <cassert>
#include <iostream>
using namespace dwl;
int main(){
 using enum Preparation;
 for(auto occupied:{Hands{101},Hands{0,102},Hands{0,0,103},Hands{0,0,0,104}}){
  CarryRequest q;
  q.queue(1,1,occupied,0);
  assert(q.step(1,1,occupied,80,true,true)==Wait); // equip motion in progress
  assert(q.step(1,1,occupied,100,false,false)==Wait); // worn model not ready yet
  assert(q.step(1,1,occupied,210,false,true)==Release);
  for(int i=0;i<100;++i){
   q.queue(2,2,{},215+i);
   assert(q.step(1,1,occupied,215+i,false,true)==Wait);
  }
  assert(q.step(1,1,{},330,false,true)==Wait);
  assert(q.step(1,1,{},370,false,true)==Begin);
  assert(q.step(1,1,occupied,400,false,true)==Wait);
  assert(q.step(1,1,occupied,5600,false,true)==Cancel);
  assert(q.step(1,1,Hands{99},500,false,true)==Cancel);
  assert(q.step(2,1,{},500,false,true)==Cancel);
 }
 CarryRequest q;
 q.queue(1,1,{51,52,53},0);
 assert(q.step(1,1,{51,52,53},0,false,true)==Release);
 assert(q.step(1,1,{0,52,53},170,false,true)==Release);
 assert(q.step(1,1,{0,0,53},340,false,true)==Release);
 assert(q.step(1,1,{},520,false,true)==Begin);
 std::cout<<"PASS offhand release, delayed equipment, input repeat, timeout, changing loadout\n";
}
