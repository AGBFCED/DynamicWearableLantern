#include "State.h"
#include <cassert>
#include <iostream>
using namespace dwl;
int main(){
 Settings p;p.position=2;p.hotkey=57;p.hudX=26;p.hudY=84;p.lightBrightness=180;p.lightRadius=225;p.hudStyle=NordicHud;p.hudPercent=false;p.hudLabel=false;p.hudScale=132;p.hudLength=75;p.hudHeight=112;p.burnMinutes=22;p.autoRefill=false;p.hudSeconds=8;p.hudMode=Always;
 Session session;session.Load(p);assert(session.config==p);session.Restore(500000,true);
 session.ResetGameplay();assert(session.config==p&&!session.lit&&session.fuel==Capacity(p));
 session.Restore(999,true);assert(session.config==p&&session.lit&&session.fuel==999);
 p.hotkey=20;session.Change(p);session.ResetGameplay();assert(session.config==p);
 std::cout<<"PASS profile settings survive old save, new game, and pending profile write; fuel/lit reset or restore separately\n";
}
