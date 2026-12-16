#include <RE/B/BSModelDB.h>
bool DWLMockDemand(const char* p,RE::NiPointer<RE::NiNode>& m){return RE::BSModelDB::Demand(p,m,{})==RE::BSResource::ErrorCode::kNone;}
#define DWL_RIGID_HOST_TEST
#include "RigidHeldDisplay.h"
#include <cassert>
#include <iostream>
using namespace RE;using namespace dwl;
int main(){
 NiNode player,armor,shield,grip,anchor,swing,sourceAnchor,sourceSwing;
 anchor.name="DWL_Held_SMP_Anchor";swing.name="DWL_Held_SMP_Swing";grip.name="DWL_Held_Grip";
 BSGeometry os,oa,flame,sa,ss;oa.name=sa.name="ring";os.name=ss.name="casing";flame.name="DWL_Held_EmbeddedFlame";
 SkinData one;NiAVObject* ab=&anchor,*sb=&swing;SkinInstance ai{&ab,&one},si{&sb,&one};oa.geometry.skinInstance.reset(&ai);os.geometry.skinInstance.reset(&si);
 armor.AttachChild(&oa,true);armor.AttachChild(&os,true);armor.AttachChild(&flame,true);
 player.AttachChild(&armor,true);player.AttachChild(&shield,true);shield.AttachChild(&grip,true);grip.AttachChild(&anchor,true);grip.AttachChild(&swing,true);
 sourceAnchor.AttachChild(&sa,true);sourceSwing.AttachChild(&ss,true);
 BSModelDB::a=&sourceAnchor;BSModelDB::s=&sourceSwing;
 using C=std::chrono::steady_clock;const auto t=C::now();RigidHeldDisplay d;
 assert(d.Sync(&player,&armor,&swing,1,true,t)==RigidHeldDisplay::Status::Active);
 assert(oa.culled&&os.culled&&!flame.culled&&anchor.kids.size()==1&&swing.kids.size()==1);
 assert(d.Sync(&player,&armor,&swing,1,true,t)==RigidHeldDisplay::Status::Active&&anchor.kids.size()==1);
 d.Reset();assert(!oa.culled&&!os.culled&&anchor.kids.empty()&&swing.kids.empty());
 swing.denyAttach=true;assert(d.Sync(&player,&armor,&swing,1,true,t)==RigidHeldDisplay::Status::Fallback);
 assert(!oa.culled&&!os.culled&&anchor.kids.empty());swing.denyAttach=false;d.Reset();
 sourceSwing.badUpdate=true;assert(d.Sync(&player,&armor,&swing,1,true,t)==RigidHeldDisplay::Status::Fallback);
 assert(anchor.kids.empty()&&swing.kids.empty()&&!oa.culled&&!os.culled);sourceSwing.badUpdate=false;d.Reset();
 BSModelDB::s=nullptr;assert(d.Sync(&player,&armor,&swing,1,true,t)==RigidHeldDisplay::Status::Fallback&&!oa.culled&&!os.culled);
 BSModelDB::s=&sourceSwing;d.Reset();
 shield.DetachChild(&grip);armor.AttachChild(&grip,true);
 swing.world.translate={5,3,2};
 assert(d.Sync(&player,&armor,&swing,1,true,t)==RigidHeldDisplay::Status::Active&&player.kids.size()==4&&swing.kids.empty());
 assert(player.kids.back()->world.translate.x==5.f);
 swing.world.translate={7,3,2};
 assert(d.Sync(&player,&armor,&swing,1,true,t)==RigidHeldDisplay::Status::Active&&player.kids.back()->world.translate.x==7.f);
 assert(d.Sync(&player,&armor,&swing,1,false,t)==RigidHeldDisplay::Status::Off&&player.kids.size()==2&&!oa.culled&&!os.culled);
 oa.SetAppCulled(true);
 assert(d.Sync(&player,&armor,&swing,1,true,t)==RigidHeldDisplay::Status::Active);
 d.Reset();assert(oa.culled&&!os.culled&&!flame.culled);
 std::cout<<"PASS exact coverage, one-model attach, idempotence, missing assets, partial attach rollback, invalid bounds, root follower and clear\n";
}
