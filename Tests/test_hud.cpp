#include "State.h"
#include <cassert>
#include <cstdint>
#include <iostream>
int main(){
 using namespace dwl;
 Settings s;
 assert(s.hudX==1&&s.hudY==94);
 s.hudX=-100;s.hudY=200;auto norm=Normalize(s);
 assert(norm.hudX==0&&norm.hudY==100);
 auto [x1,y1]=HudAnchor(1920,1080,190,42,s);
 assert(x1==8&&y1+42==1072);
 s.hudX=100;s.hudY=0;auto [x2,y2]=HudAnchor(1920,1080,190,42,s);
 assert(x2+190==1912&&y2==8);
 auto [x3,y3]=HudAnchor(40,30,190,42,s);
 assert(x3==0&&y3==0);
 assert(FuelPercent(0,s)==0&&FuelPercent(1,s)==1&&FuelPercent(Capacity(s),s)==100);
 assert(FuelPercent(0xffffffffu,s)==100);
 Session state;state.Load(s);
 auto changes=state.config;changes.hotkey=29;changes.hudY=12;state.Change(changes);
 assert(state.config.hotkey==29&&state.config.hudY==12);
 Capture c;c.Begin();assert(c.Feed(35,true,true)&&c.Take()==35);c.Begin();
 assert(c.Feed(1,true,true)&&c.Take()==-1);
 std::cout<<"PASS: HUD position bounds, event fuel percent, keyboard capture and instant settings.\n";
}
