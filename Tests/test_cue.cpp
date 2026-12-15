#include "LanternCue.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace dwl;
 LanternCue c;
 assert(!c.ready(5000));
 c.begin(ActionCue::Ignite,1000);
 assert(!c.ready(1434)&&c.ready(1435));
 c.waitForMarker=true;
 assert(!c.ready(2249)&&c.ready(2250)); // graph timeout is bounded
 c.marker=true;
 assert(!c.ready(1200)&&c.ready(1435)); // marker cannot cut off the sound tail
 c.cancel();assert(!c.active()&&!c.ready(99999));
 c.begin(ActionCue::Snuff,50);
 assert(!c.ready(459)&&c.ready(460)); // separate snuff cue length
 c.waitForMarker=true;
 assert(!c.ready(600));c.marker=true;assert(c.ready(600));
 assert(EventOpacity(-1)==0&&EventOpacity(0)==0&&EventOpacity(340)==0.5f&&EventOpacity(680)==1.0f&&EventOpacity(5000)==1.0f);
 assert(EventOpacity(170)<EventOpacity(340)&&EventOpacity(340)<EventOpacity(510));
 std::cout<<"PASS: audio tails, marker gating, timeout, cancel, smooth event fade.\n";
}
