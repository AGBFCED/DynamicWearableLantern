#include <RE/Skyrim.h>
#include "HeldVisibility.h"
#include <cassert>
#include <iostream>
using namespace RE;
using namespace dwl;
int main(){
 using namespace carry;
 constexpr HeldView drawn{true,true,false},sheathed{true,false,false},first{false,false,false},bow{true,true,true};
 static_assert(drawn.WristOnly()&&!sheathed.WristOnly()&&!bow.WristOnly());
 static_assert(drawn.CanRestore(1,0)&&sheathed.CanRestore(1,0)&&HeldView{true,false,true}.CanRestore(1,0));
 static_assert(!first.CanRestore(1,0)&&!bow.CanRestore(1,0)&&!HeldView{false,true,false}.CanRestore(1,0));
 static_assert(!sheathed.CanRestore(.5f,0)&&!drawn.CanRestore(1,1));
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
 auto restore=[&](HeldView view){Restore(&actor,&clone,&grip,view);};
 auto fade=[&]{
  clone.culled=solid.culled=fire.culled=true;
  clone.fadeAmount=0.f;solid.fadeAmount=.15f;fire.fadeAmount=.25f;
  metal.alpha=.3f;metal.opacity=.4f;
 };
 auto unchanged=[&]{
  assert(clone.culled&&solid.culled&&metal.alpha==.3f&&metal.opacity==.4f);
  assert(clone.fadeAmount==0.f&&solid.fadeAmount==.15f);
 };
 auto visible=[&]{
  assert(!clone.culled&&!solid.culled&&metal.opacity==1&&metal.alpha==1);
  assert(clone.fadeAmount==1&&solid.fadeAmount==1);
  assert(fire.culled&&glow.alpha==.3f&&glow.opacity==.4f&&fire.fadeAmount==.25f);
 };
 fade();actor.invisible=1;restore(sheathed);unchanged();
 actor.invisible=0;actor.opacity=.7f;restore(sheathed);unchanged();
 actor.opacity=1;restore(first);unchanged();restore(bow);unchanged();
 restore(sheathed);visible();
 for(int i=0;i<100;++i){
  fade();restore(drawn);visible();
  fade();restore(sheathed);visible();
  // Late fade applied by a later animation pass, without an equip event.
  solid.fadeAmount=.25f;clone.fadeAmount=0.f;restore(sheathed);visible();
 }
 grip.name="hdtSSEPhysics_AutoRename_Armor_AA001234 DWL_Held_Grip";
 fade();restore(sheathed);visible();
 metal.refs=2;metal.alpha=.15f;metal.opacity=.12f;restore(sheathed);
 assert(metal.alpha==.15f&&metal.opacity==.12f);
 metal.refs=1;fade();bone=&handNode;restore(sheathed);unchanged();
 bone=&pivot;grip.name="SHIELD";restore(sheathed);unchanged();
 grip.name="DWL_Held_Grip";handNode.name="NPC R Hand [RHnd]";restore(sheathed);unchanged();
 handNode.name="NPC L Hand [LHnd]";actor.root.AttachChild(&clone,true);
 Restore(&actor,&actor.root,&grip,sheathed);unchanged();
 std::cout<<"PASS 100 draw/sheath cycles, late fade, SMP renaming, first person and exclusions\n";
}
