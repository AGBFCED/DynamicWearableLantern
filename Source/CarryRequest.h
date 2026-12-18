#pragma once
#include <cstdint>
#include <array>
namespace dwl {
// Only conflicts present when the user requests hand carry can be cleared.
// Store IDs, never an actor, inventory entry or scene pointer, between ticks.
enum class Conflict : unsigned { Both, Shield, Left, Spell, None };
struct Obstruction {
 Conflict type=Conflict::None;
 std::uint32_t id=0;
 constexpr explicit operator bool() const{return id!=0;}
 constexpr bool operator==(const Obstruction&)const=default;
};
struct Hands {
 std::uint32_t both=0,shield=0,left=0,spell=0;
 constexpr Obstruction first() const{
  if(both)return {Conflict::Both,both};
  if(shield)return {Conflict::Shield,shield};
  if(left)return {Conflict::Left,left};
  if(spell)return {Conflict::Spell,spell};
  return {};
 }
 constexpr bool matches(Obstruction o)const{
  switch(o.type){
   case Conflict::Both:return both==o.id;
   case Conflict::Shield:return shield==o.id;
   case Conflict::Left:return left==o.id;
   case Conflict::Spell:return spell==o.id;
   default:return false;
  }
 }
};
enum class Preparation { Wait, Release, Begin, Cancel };
struct CarryRequest {
 int item=-1,source=-1;
 Hands initial{};
 std::int64_t until=0,readyAt=0;
 std::array<bool,4> sent{};
 constexpr bool active()const{return item>=0;}
 constexpr void queue(int id,int kind,Hands conflicts,std::int64_t now){
  if(!active())*this={id,kind,conflicts,now+5500,now};
 }
 constexpr Preparation step(int id,int kind,Hands nowHeld,std::int64_t now,bool motionBusy,bool rigReady){
  if(!active()||item!=id||source!=kind||now>=until)return Preparation::Cancel;
  auto first=nowHeld.first();
  if(first&&!initial.matches(first))return Preparation::Cancel;
  if(motionBusy||now<readyAt)return Preparation::Wait;
  if(!first)return rigReady?Preparation::Begin:Preparation::Wait;
  if(!rigReady)return Preparation::Wait;
  auto& attempted=sent[static_cast<unsigned>(first.type)];
  if(attempted)return Preparation::Wait;
  attempted=true;
  readyAt=now+150;
  return Preparation::Release;
 }
};
}
