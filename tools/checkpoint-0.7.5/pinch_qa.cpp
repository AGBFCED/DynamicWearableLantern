#include "HeldPoseMath.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace dwl::heldpose;
 const auto p=FindPinch({-3,0,0},{3,0,0},{0,-2,2},{0,2,2});
 assert(std::abs(p.gap-2.f)<1e-6f&&Len(p.point-V{0,0,1})<1e-6f);
 assert(FindPinch({0,0,0},{0,0,0},{0,0,0},{0,1,0}).gap<0.f);
 const auto q=FindPinch({-2,0,0},{2,0,0},{4,-1,0},{4,1,0});
 assert(std::abs(q.gap-2.f)<1e-6f&&Len(q.point-V{3,0,0})<1e-6f);
 std::cout<<"PASS pinch intersection, endpoint, and degenerate fallbacks\n";
}
