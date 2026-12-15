#include "State.h"
#include <cassert>
#include <cstring>
#include <iostream>
int main(){
 using namespace dwl;
 Session a;
 assert(a.fuel==1800000 && !a.lit);
 assert(!a.Toggle(false) && !a.Burn(10));
 assert(a.Toggle(true) && !a.Burn(600000) && a.fuel==1200000);
 assert(a.Toggle(true) && !a.Burn(600000) && a.fuel==1200000);
 assert(a.Toggle(true) && a.Burn(1200000) && a.fuel==0 && !a.lit);
 assert(!a.Toggle(true) && std::strstr(a.Path(),"_OFF"));
 assert(!a.Burn(1000) && a.fuel==0);
 a.Refill();assert(a.fuel==1800000&&!a.lit);
 assert(a.Toggle(true)&&!a.Burn(900000));
 auto conf=a.config;conf.position=2;conf.burnMinutes=60;a.Change(conf);
 assert(a.fuel==1800000&&a.lit&&std::strstr(a.Path(),"FrontLeft_ON"));
 a.Load(conf);assert(a.fuel==3600000&&!a.lit);
 a.Restore(80000,true);assert(a.fuel==80000&&a.lit);
 a.Restore(0,true);assert(!a.lit&&!a.Toggle(true));
 a.Restore(6000000,true);assert(a.lit&&a.fuel==3600000);
 assert(a.Burn(3601000)&&!a.lit&&a.fuel==0);
 conf.burnMinutes=0;conf.hudSeconds=99;conf.hudMode=8;
 assert(Capacity(conf)==60000&&Normalize(conf).hudSeconds==30&&Normalize(conf).hudMode==EventOnly);
 for(int mode=Always;mode<=Off;++mode){
  conf.hudMode=mode;
  for(bool worn:{false,true})for(bool playable:{false,true})for(bool event:{false,true})
   assert(ShowHud(conf,worn,playable,event)==(worn&&playable&&(mode==Always||(mode==EventOnly&&event))));
 }
 std::cout<<"PASS: full/empty fuel, exhaustion, refill, capacity scaling, save-state bounds, HUD truth table.\n";
}
