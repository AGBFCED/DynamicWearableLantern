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
 BSGeometry os,oa,flame,sa,ss,sf;oa.name=sa.name="ring";os.name=ss.name="casing";flame.name="DWL_Held_EmbeddedFlame";sf.name="DWL_RenderEmbeddedFlame";sf.culled=true;
 SkinData one;NiAVObject* ab=&anchor,*sb=&swing;SkinInstance ai{&ab,&one},si{&sb,&one};oa.geometry.skinInstance.reset(&ai);os.geometry.skinInstance.reset(&si);flame.geometry.skinInstance.reset(&si);
 armor.AttachChild(&oa,true);armor.AttachChild(&os,true);armor.AttachChild(&flame,true);
 player.AttachChild(&armor,true);player.AttachChild(&shield,true);shield.AttachChild(&grip,true);grip.AttachChild(&anchor,true);grip.AttachChild(&swing,true);
 sourceAnchor.AttachChild(&sa,true);sourceSwing.AttachChild(&ss,true);sourceSwing.AttachChild(&sf,true);
 BSModelDB::a=&sourceAnchor;BSModelDB::s=&sourceSwing;
 using C=std::chrono::steady_clock;const auto t=C::now();RigidHeldDisplay d;
 assert(d.Sync(&player,&armor,&swing,1,true,true,t)==RigidHeldDisplay::Status::Active);
 assert(oa.culled&&os.culled&&flame.culled&&player.kids.size()==4&&swing.kids.empty());
 auto* ownedFlame=player.kids.back()->GetObjectByName(BSFixedString("DWL_RenderEmbeddedFlame"));
 assert(ownedFlame&&!ownedFlame->culled&&d.LightSocket(&armor).bone==player.kids.back().get());
 assert(d.Sync(&player,&armor,&swing,1,true,true,t)==RigidHeldDisplay::Status::Active&&player.kids.size()==4);
 d.Reset();assert(!oa.culled&&!os.culled&&anchor.kids.empty()&&swing.kids.empty());
 player.denyAttach=true;assert(d.Sync(&player,&armor,&swing,1,true,true,t)==RigidHeldDisplay::Status::Fallback);
 assert(!oa.culled&&!os.culled&&anchor.kids.empty());player.denyAttach=false;d.Reset();
 sourceSwing.badUpdate=true;assert(d.Sync(&player,&armor,&swing,1,true,true,t)==RigidHeldDisplay::Status::Fallback);
 assert(anchor.kids.empty()&&swing.kids.empty()&&!oa.culled&&!os.culled);sourceSwing.badUpdate=false;d.Reset();
 BSModelDB::s=nullptr;assert(d.Sync(&player,&armor,&swing,1,true,true,t)==RigidHeldDisplay::Status::Fallback&&!oa.culled&&!os.culled);
 BSModelDB::s=&sourceSwing;d.Reset();
 shield.DetachChild(&grip);armor.AttachChild(&grip,true);
 swing.world.translate={5,3,2};
 assert(d.Sync(&player,&armor,&swing,1,true,true,t)==RigidHeldDisplay::Status::Active&&player.kids.size()==4&&swing.kids.empty());
 auto actual=d.LightSocket(&armor);
 assert(player.kids.back()->world.translate.x==5.f&&actual.bone==player.kids.back().get());

 swing.world.translate={7,3,2};
 assert(d.Sample(&player)&&player.kids.back()->world.translate.x==7.f);
 auto* currentFlame=player.kids.back()->GetObjectByName(BSFixedString("DWL_RenderEmbeddedFlame"));
 auto* currentBody=player.kids.back()->GetObjectByName(BSFixedString("casing"));
 assert(currentFlame&&currentBody&&currentFlame->world.translate.x==7.f&&currentBody->world.translate.x==7.f);
 assert(d.Sync(&player,&armor,&swing,1,true,false,t)==RigidHeldDisplay::Status::Active&&currentFlame->culled&&flame.culled);
 assert(d.Sync(&player,&armor,&swing,1,false,true,t)==RigidHeldDisplay::Status::Off&&player.kids.size()==2&&!oa.culled&&!os.culled&&!flame.culled);
 oa.SetAppCulled(true);
 assert(d.Sync(&player,&armor,&swing,1,true,true,t)==RigidHeldDisplay::Status::Active);
 d.Reset();assert(oa.culled&&!os.culled&&!flame.culled);
 NiNode gpuTemplate;
 BSGeometry gp,gf;gp.name="casing";gf.name="DWL_RenderEmbeddedFlame";gf.culled=true;
 NiAVObject* donorBone=&grip;
 const NiTransform* donorTransform=&grip.world;
 const NiTransform* liveTransform=&swing.world;
 SkinInstance donor{&donorBone,&one,&one,&donorTransform,&grip};
 gp.geometry.skinInstance.reset(&donor);gf.geometry.skinInstance.reset(&donor);
 gpuTemplate.AttachChild(&gp,true);gpuTemplate.AttachChild(&gf,true);
 si.skinPartition=&one;si.boneWorldTransforms=&liveTransform;si.rootParent=&armor;
 BSModelDB::physics=&gpuTemplate;
 oa.SetAppCulled(false);
 assert(d.Sync(&player,&armor,&swing,1,true,true,t)==RigidHeldDisplay::Status::Physics);
 assert(RigidHeldDisplay::InUse(RigidHeldDisplay::Status::Physics));
 auto* owned=player.kids.back()->GetObjectByName(BSFixedString("casing"))->AsGeometry();
 assert(owned&&owned!=&gp&&owned->geometry.skinInstance.get()!=&donor);
 assert(owned->geometry.skinInstance->bones[0]==&swing&&owned->geometry.skinInstance->boneWorldTransforms[0]==&swing.world);
 assert(donor.bones[0]==&grip&&donor.boneWorldTransforms[0]==&grip.world&&si.bones[0]==&swing);
 assert(oa.culled&&os.culled&&flame.culled&&!d.LightSocket(&armor).bone);
 assert(d.Sample(&player));d.Reset();assert(!oa.culled&&!os.culled&&!flame.culled);
 gpuTemplate.deepAlias=true;
 assert(d.Sync(&player,&armor,&swing,1,true,true,t)==RigidHeldDisplay::Status::Active);
 assert(donor.bones[0]==&grip&&donor.boneWorldTransforms[0]==&grip.world);
 d.Reset();
 std::cout<<"PASS independent skin binds original live HDT transform, exact fallback on alias, original skin unchanged\n";
 std::cout<<"PASS body/flame/light socket alignment, lit toggling, sample update, original visibility restore, invalid bounds and missing asset rollback\n";
}
