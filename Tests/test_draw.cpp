#include <RE/Skyrim.h>
#include "HeldVisibility.h"
#include <cassert>
#include <iostream>
using namespace RE;
using namespace dwl;
int main(){
 using namespace carry;
 assert(!CanRestore(false,true,false,1,0)&&!CanRestore(true,false,false,1,0));
 assert(!CanRestore(true,true,true,1,0)&&!CanRestore(true,true,false,.5f,0));
 assert(!CanRestore(true,true,false,1,1)&&CanRestore(true,true,false,1,0));
 PlayerCharacter actor;
 NiNode handNode,grip,pivot,clone;
 handNode.name="NPC L Hand [LHnd]";grip.name="DWL_Held_Grip";
 handNode.AttachChild(&grip,true);grip.AttachChild(&pivot,true);
 BSGeometry solid,fire;
 solid.name="DWL_NordSquare_NordRoof";fire.name="DWL_Held_EmbeddedFlame";
 NiAVObject* bone=&pivot;SkinData one;SkinInstance skin{&bone,&one};
 BSLightingShaderProperty metal,glow;
 solid.geometry.skinInstance.reset(&skin);fire.geometry.skinInstance.reset(&skin);
 solid.geometry.properties[1].reset(&metal);fire.geometry.properties[1].reset(&glow);
 clone.AttachChild(&solid,true);clone.AttachChild(&fire,true);
 clone.culled=solid.culled=fire.culled=true;
 actor.invisible=1;Restore(&actor,&clone,&grip);
 assert(clone.culled&&solid.culled&&metal.alpha==.3f);
 actor.invisible=0;Restore(&actor,&clone,&grip);
 assert(!clone.culled&&!solid.culled&&metal.opacity==1&&metal.alpha==1);
 assert(fire.culled&&glow.alpha==.3f&&glow.opacity==.4f);
 metal.refs=2;metal.alpha=.15f;Restore(&actor,&clone,&grip);
 assert(metal.alpha==.15f);
 solid.culled=true;bone=&handNode;Restore(&actor,&clone,&grip);assert(solid.culled);
 std::cout<<"PASS drawn visibility and flame, shared material, actor and foreign skin exclusions\n";
}
