#include "LanternCue.h"
#include "OarLanternMotion.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace dwl;
 LanternCue c;assert(!c.ready(5000)&&!c.audioDue(5000));
 c.begin(ActionCue::Ignite,1000);
 assert(c.audioDue(1000)&&!c.ready(5000));
 c.markAudio(1000);
 assert(!c.ready(1434)&&c.ready(1435));
 c.begin(ActionCue::Ignite,1000);c.waitForMarker=true;
 assert(!c.audioDue(1234)&&c.audioDue(1235));c.markAudio(1240);
 assert(!c.ready(2069)&&c.ready(2070));
 c.marker=true;assert(!c.ready(1964)&&c.ready(1965));
 assert(NeedsHostStop(false)&&!NeedsHostStop(true));
 assert(MotionLeaseMs(MotionVerb::Ignite)>965&&MotionLeaseMs(MotionVerb::Snuff)>900);
 c.cancel();assert(!c.active()&&!c.ready(99999));
 c.begin(ActionCue::Snuff,50);c.waitForMarker=true;
 assert(!c.audioDue(244)&&c.audioDue(245));c.markAudio(245);c.marker=true;
 assert(!c.ready(949)&&c.ready(950));
 assert(EventOpacity(-1)==0&&EventOpacity(0)==0&&EventOpacity(340)==0.5f&&EventOpacity(680)==1.0f&&EventOpacity(5000)==1.0f);
 assert(OarMotionID(0,MotionVerb::Equip)==1&&OarMotionID(1,MotionVerb::Ignite)==5&&OarMotionID(2,MotionVerb::Snuff)==9&&OarMotionID(3,MotionVerb::Snuff)==0);
 std::cout<<"PASS: synchronized action sound+cue, bounded fallback, cancellation and HUD fade.\n";
}
