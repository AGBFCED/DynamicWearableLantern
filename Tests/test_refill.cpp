#include "LanternCue.h"
#include <cassert>
#include <iostream>
using namespace dwl;
int main(){
 OilIntent delayed;
 delayed.queue(1,1000);delayed.queue(1,1500);
 assert(!delayed.take(1,2000,false)&&delayed.take(1,2100,true)&&!delayed.take(1,2200,true));
 delayed.queue(1,2300);assert(!delayed.take(2,2400,true)&&!delayed.take(1,2500,true));
 delayed.queue(1,2600);delayed.queue(1,5200);assert(!delayed.take(1,5800,true));
 Session s;
 assert(s.config.refillKey==27&&KeyAction(s.config,27)==Binding::None);
 assert(!BindKey(s.config,Binding::Refill,21));
 assert(ManualOil(s,true)==OilCheck::Disabled);
 s.config.autoRefill=false;
 assert(ManualOil(s,true)==OilCheck::Full);
 assert(KeyAction(s.config,27)==Binding::Refill);
 for(int k:{-1,1,37,38,256})assert(!BindKey(s.config,Binding::Refill,k));
 Capture c;c.Begin();assert(c.Feed(25,true,true));
 assert(BindKey(s.config,Binding::Refill,c.Take()));
 assert(KeyAction(s.config,25)==Binding::Refill&&KeyAction(s.config,27)==Binding::None);
 for(auto b:{Binding::Light,Binding::Transfer})assert(!BindKey(s.config,b,25));
 for(int light=2;light<256;++light)for(int move=2;move<256;++move){
  Settings cfg;cfg.autoRefill=false;cfg.hotkey=light;cfg.transferKey=move;
  const auto n=Normalize(cfg);
  assert(n==Normalize(n));
  assert(KeyAction(n,n.hotkey)==Binding::Light&&KeyAction(n,n.transferKey)==Binding::Transfer);
  assert(KeyAction(n,n.refillKey)==Binding::Refill);
 }
 for(auto mode:{SwitchMode::Normal,SwitchMode::Combat})
 for(auto remaining:{0u,4500u,60000u})for(bool on:{false,true}){
  s.Restore(remaining,on);
  assert(ManualOil(s,true)==OilCheck::Ready);
  auto wasOn=s.lit;
  LanternCue cue;cue.begin(ActionCue::Refill,1000,mode);
  cue.keepLit=s.lit;
  cue.updateMode(SwitchMode::Combat);
  assert(!cue.audioDue(1520)&&!cue.ready(1519)&&cue.ready(1520));
  if(remaining<520)s.Burn(520);
  s.Refill();if(cue.keepLit)s.lit=true;
  cue.cancel();
  assert(!cue.ready(1700)&&s.lit==wasOn&&ManualOil(s,true)==OilCheck::Full);
  s.Restore(remaining,on);
  cue.begin(ActionCue::Refill,1000,mode);cue.cancel();
  assert(!cue.ready(1520)&&s.fuel==remaining&&!cue.keepLit);
 }
 std::cout<<"PASS manual oil, 64516 key mappings, combat contact timing, cancellation, light state\n";
}
