#include "LanternCue.h"
#include "LanternArms.h"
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
 c.marker=true;assert(!c.ready(1999)&&c.ready(2000));
 assert(MotionMs(MotionVerb::Ignite)>=1000&&MotionMs(MotionVerb::Snuff)>=940);
 c.cancel();assert(!c.active()&&!c.ready(99999));
 c.begin(ActionCue::Snuff,50);c.waitForMarker=true;
 assert(!c.audioDue(244)&&c.audioDue(245));c.markAudio(245);c.marker=true;
 assert(!c.ready(989)&&c.ready(990));
 assert(EventOpacity(-1)==0&&EventOpacity(0)==0&&EventOpacity(340)==0.5f&&EventOpacity(680)==1.0f&&EventOpacity(5000)==1.0f);
 assert(EquipmentGesture(-1,0,true,false)==MotionVerb::Equip);
 assert(EquipmentGesture(0,-1,true,false)==MotionVerb::Unequip);
 assert(EquipmentGesture(0,1,true,false)==MotionVerb::Equip);
 assert(!EquipmentGesture(0,0,true,true));
 assert(!EquipmentGesture(-1,1,false,false));
 assert(EquipmentGesture(-1,1,false,true)==MotionVerb::Equip);
 assert(std::string_view(ArticulatedArm(0)[0])=="NPC R UpperArm [RUar]");
 assert(std::string_view(ArticulatedArm(2)[0])=="NPC L UpperArm [LUar]");
 std::cout<<"PASS: synchronized action sound+cue, bounded fallback, cancellation and HUD fade.\n";
}
