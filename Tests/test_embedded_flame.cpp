#include "EmbeddedFlame.h"
#include "State.h"
#include <cassert>
#include <string_view>
#include <iostream>
int main(){
 using namespace dwl;
 RE::NiNode actorRoot,armorRoot,firstRoot;
 RE::BSGeometry iron,nordicAtlas,legacy;
 RE::TESObjectARMO worn;
 RE::TESObjectARMA addon;
 RE::BipedAnim biped;
 RE::TESObjectCELL cell;
 RE::PlayerCharacter p{&actorRoot,&cell,&biped};
 iron.name="DWL_Iron_EmbeddedFlame057";iron.culled=true;
 nordicAtlas.name="DWL_Nordic_EmbeddedFlame057_Atlas";nordicAtlas.culled=true;
 legacy.name="DWL_Test_DWL_FlameVisual";
 armorRoot.childBone=&iron;
 biped.objects[0].item=&worn;biped.objects[0].partClone.reset(&armorRoot);
 assert(actorRoot.childBone==nullptr);
 auto r=SyncEmbeddedFlame(&p,0,false,&worn,&addon);
 assert(r.selected==1&&r.revealed==0&&iron.culled);
 r=SyncEmbeddedFlame(&p,0,true,&worn,&addon);
 assert(r.selected==1&&r.revealed==1&&!iron.culled);
 r=SyncEmbeddedFlame(&p,0,false,&worn,&addon);
 assert(r.selected==1&&r.revealed==0&&iron.culled);
 armorRoot.childBone=&nordicAtlas;
 r=SyncEmbeddedFlame(&p,1,true,&worn,&addon);
 assert(r.selected==1&&r.revealed==1&&!nordicAtlas.culled);
 r=SyncEmbeddedFlame(&p,0,true,&worn,&addon);
 assert(r.selected==0&&nordicAtlas.culled);
 actorRoot.childBone=&legacy;
 // A stale actor-root mesh must not supersede the authoritative equipped part.
 r=SyncEmbeddedFlame(&p,1,true,&worn,&addon);
 assert(r.selected==1&&r.oldMeshes==0);
 biped.objects[0].partClone.reset();
 r=SyncEmbeddedFlame(&p,0,true,&worn,&addon);
 assert(r.selected==0&&r.oldMeshes==1&&legacy.culled);
 actorRoot.childBone=&iron;
 r=SyncEmbeddedFlame(&p,0,true,&worn,&addon);
 assert(r.selected==1&&r.revealed==1&&!iron.culled);
 RE::NiNode donor,swing;
 RE::NiAVObject* bones[]={&swing};
 RE::NiTransform draw{{30,10,90},1.3f};
 const RE::NiTransform* poses[]={&draw};
 RE::NiSkinData::BoneData dataBind{{{-10,-15,-70}}};
 RE::NiSkinData data{1,&dataBind};
 RE::NiSkinInstance skin{bones,RE::NiPointer<RE::NiSkinData>(&data),poses};
 iron.geometry.skinInstance.reset(&skin);
 iron.model.modelBound.center={10,15,58};
 donor.name=ironParticles;donor.SetAppCulled(true);
 actorRoot.world.translate={1.f,2.f,3.f};
 actorRoot.world.scale=2.f;
 actorRoot.AttachChild(&donor,true);
 BakedDonor pair{&iron,&donor,0};
 auto vis=ApplyDonor(pair,true,1.f);
 assert(vis.particles==1&&vis.revealed==1&&!donor.GetAppCulled());
 assert(donor.parent==&actorRoot&&actorRoot.children==1);
 assert(std::abs(donor.world.translate.z-(90.f-12.f*1.3f))<.0001f);
 assert(std::abs(donor.world.scale-1.3f)<.0001f); // no double donor scale
 assert(std::abs((actorRoot.world*donor.local).translate.z-donor.world.translate.z)<.0001f);
 vis=ApplyDonor(pair,false,2.f);
 assert(vis.revealed==0&&vis.particles==0&&donor.GetAppCulled());
 iron.geometry.skinInstance.reset();
 vis=ApplyDonor(pair,true,3.f);
 assert(vis.revealed==1&&vis.particles==0&&donor.GetAppCulled()); // donor atlas only without a valid fit
 for(int kind=0;kind<2;++kind)for(int pos=0;pos<3;++pos){
  assert(std::string_view(EmbeddedModelPath(kind,pos))==ModelPath(kind,pos,true));
  assert(std::string_view(EmbeddedModelPath(kind,pos))!=ModelPath(kind,pos,false));
 }
 std::cout<<"PASS: equipped Biped clone recovery, actor tree fallback, embedded donor-only visibility/transform, old model identification, stable worn models.\n";
}
