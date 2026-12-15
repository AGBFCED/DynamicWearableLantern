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
 iron.name="DWL_Iron_EmbeddedFlame056";iron.culled=true;
 nordicAtlas.name="DWL_Nordic_EmbeddedFlame056_Atlas";nordicAtlas.culled=true;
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
 biped.objects[0].partClone.reset();
 actorRoot.childBone=&legacy;
 r=SyncEmbeddedFlame(&p,0,true,&worn,&addon);
 assert(r.selected==0&&r.oldMeshes==1&&legacy.culled);
 actorRoot.childBone=&iron;
 r=SyncEmbeddedFlame(&p,0,true,&worn,&addon);
 assert(r.selected==1&&r.revealed==1&&!iron.culled);
 for(int kind=0;kind<2;++kind)for(int pos=0;pos<3;++pos){
  assert(std::string_view(EmbeddedModelPath(kind,pos))==ModelPath(kind,pos,true));
  assert(std::string_view(EmbeddedModelPath(kind,pos))!=ModelPath(kind,pos,false));
 }
 std::cout<<"PASS: equipped Biped clone recovery, actor tree fallback, primary and companion cull, old model identification, stable worn models.\n";
}
