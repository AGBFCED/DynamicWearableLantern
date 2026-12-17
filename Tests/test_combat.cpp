#include "LanternCue.h"
#include <cassert>
#include <cstdio>
using namespace dwl;
struct Player {
 bool combat=true,mounted=false,swimming=false;
 bool IsOnMount()const{return mounted;}
 bool IsSwimming()const{return swimming;}
 bool IsInCombat()const{return combat;}
};
int main(){
 Player p;
 assert(SwitchFor<Player>(nullptr,0)==SwitchMode::Blocked);
 assert(SwitchFor(&p,-1)==SwitchMode::Blocked);
 assert(SwitchFor(&p,2*kLanternKinds)==SwitchMode::Blocked);
 for(int kind=0;kind<2*kLanternKinds;++kind){
  p={};
  auto mode=SwitchFor(&p,kind);
  assert(mode==SwitchMode::Combat);
  Session state;
  LanternCue cue;
  for(auto verb:{ActionCue::Ignite,ActionCue::Snuff}){
   cue.begin(verb,1000,mode);
   assert(cue.audioDue(1000)&&!cue.ready(1000));
   cue.markAudio(1000);
   assert(!cue.audioDue(1000)&&cue.ready(1000));
   assert(state.Toggle(true)&&state.lit==(verb==ActionCue::Ignite));
   auto before=state.fuel;
   assert(!state.Burn(1000)&&state.fuel==before-(state.lit?1000:0));
   cue.cancel();
   assert(!cue.active()&&!cue.ready(1001)&&!cue.immediate);
   // Combat begins before the gesture's sound, or after it already played.
   for(bool played:{false,true}){
    cue.begin(verb,2000);
    cue.marker=cue.waitForMarker=true;
    if(played)cue.markAudio(2350);
    cue.updateMode(mode);
    assert(cue.audioDue(2360)==!played);
    if(!played)cue.markAudio(2360);
    assert(cue.ready(2360)&&!cue.audioDue(2360));
    cue.cancel();
   }
  }
  state.fuel=0;
  assert(!state.Toggle(true)&&!state.lit);
  state.Refill();
  assert(state.Toggle(true)&&state.lit);
  p.mounted=true;assert(SwitchFor(&p,kind)==SwitchMode::Blocked);
  p.mounted=false;p.swimming=true;assert(SwitchFor(&p,kind)==SwitchMode::Blocked);
  p.swimming=false;p.combat=false;
  assert(SwitchFor(&p,kind)==SwitchMode::Normal);
  cue.begin(ActionCue::Ignite,3000,SwitchFor(&p,kind));
  cue.waitForMarker=cue.marker=true;
  assert(!cue.audioDue(3349)&&cue.audioDue(3350));
  cue.markAudio(3350);
  assert(!cue.ready(3519)&&cue.ready(3520));
 }
 std::printf("PASS combat ON/OFF for %d kinds, fuel, exclusions, gesture interruptions and sound timing\n",2*kLanternKinds);
}
