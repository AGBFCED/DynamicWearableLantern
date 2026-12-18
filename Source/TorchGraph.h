#pragma once
#include <cstdint>
namespace dwl {
// Skyrim's third-person MT, 1HM and magic graphs all use state 11 for
// the left torch. This class owns only writes it has made to an empty hand.
enum class TorchStance { Lowered, Weapon, Magic };
struct TorchGraph {
 static constexpr int torch=11;
 bool owned=false,accepted=false;
 TorchStance last=TorchStance::Lowered;
 std::int64_t retryAt=0;
 std::uintptr_t model=0;
 template<class Graph>
 bool update(Graph& graph,bool requested,bool otherLeft,TorchStance stance,std::uintptr_t root,std::int64_t now){
  int type=0;
  if(!root||!graph.read(type)){accepted=false;return false;}
  if(!requested||otherLeft){
   if(owned&&type==torch&&!otherLeft){
    if(!graph.write(0))return false;
    graph.send("torchUnequip");
    if(stance==TorchStance::Weapon)graph.send("WeapSoloEquip");
    if(stance==TorchStance::Magic)graph.send("Magic_Solo_Equip");
   }
   *this={};return false;
  }
  // A shield, spell or another torch supplied by another owner wins.
  if(type!=0&&(!owned||type!=torch)){*this={};return false;}
  bool changed=last!=stance||model!=root;
  if(type==0){
   if(!changed&&now<retryAt)return false;
   if(!graph.write(torch))return false;
   owned=true;changed=true;
  }
  if(changed||(!accepted&&now>=retryAt)){
   last=stance;model=root;
   accepted=graph.send(stance==TorchStance::Lowered?"torchEquip":"torchForceEquip");
   retryAt=now+(accepted?250:650);
   if(!accepted&&owned){
    int check=0;
    if(graph.read(check)&&check==torch&&graph.write(0))owned=false;
   }
  }
  return accepted;
 }
};
}
