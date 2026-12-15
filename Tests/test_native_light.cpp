#include <cassert>
#include <memory>
#include <vector>
#include "NativeLanternLight.h"
static RE::ShadowSceneNode sceneA,sceneB,*current=&sceneA;
static int allocated=0,removed=0,added=0;
static RE::NiPointLight* last{};
static std::vector<RE::NiPointLight*> points;
static RE::BSLight handle;
static bool allowRegister=true;
static RE::NiPointLight* ctor(RE::NiPointLight* p){
 ++allocated;std::construct_at(p);points.push_back(p);return p;
}
static RE::BSLight* add(RE::ShadowSceneNode* scene,RE::NiLight* p,const dwl::render::CreateLightParams& args){
 assert(args.dynamic&&args.landscape&&args.water&&args.neverFades&&!args.shadow);
 if(!allowRegister)return nullptr;
 last=static_cast<RE::NiPointLight*>(p);++added;++scene->active;
 assert(last->parent&&last->d.radius.x==380);
 return &handle;
}
static void drop(RE::ShadowSceneNode* s,const RE::NiPointer<RE::BSLight>& h){
 assert(h.get()==&handle&&last->culled&&last->d.fade==0);
 ++removed;--s->active;
}
inline std::uintptr_t REL::resolve(int id){
 switch(id){
 case 513211:return reinterpret_cast<std::uintptr_t>(&current);
 case 69583:return reinterpret_cast<std::uintptr_t>(ctor);
 case 17224:return reinterpret_cast<std::uintptr_t>(+[](RE::NiPointLight*,float){});
 case 99692:return reinterpret_cast<std::uintptr_t>(add);
 case 99698:return reinterpret_cast<std::uintptr_t>(drop);
 default:std::abort();
 }
}
int main(){
 RE::NiNode root,iron,nordic,nextRoot,sw;
 RE::BSGeometry ironFlame,nordicFlame;
 RE::NiAVObject* ironBone=&iron;
 RE::NiAVObject* nordicBone=&nordic;
 RE::NiSkinData::BoneData ironInverse{{{-10,-15,-60}}};
 RE::NiSkinData::BoneData nordicInverse{{{22,-4,-50}}};
 RE::NiSkinData ironData{1,&ironInverse},nordicData{1,&nordicInverse};
 RE::NiSkinInstance ironSkin{&ironBone,RE::NiPointer<RE::NiSkinData>(&ironData)};
 RE::NiSkinInstance nordicSkin{&nordicBone,RE::NiPointer<RE::NiSkinData>(&nordicData)};
 ironFlame.name="DWL_Test_DWL_FlameVisual";
 nordicFlame.name="DWL_Nordic_FlameVisual";
 ironFlame.geometry.skinInstance.reset(&ironSkin);
 nordicFlame.geometry.skinInstance.reset(&nordicSkin);
 ironFlame.model.modelBound.center={10,15,48};
 nordicFlame.model.modelBound.center={-22,4,35.5f};
 iron.name="SMP_renamed_IronBone";
 nordic.name="SMP_renamed_NordicBone";
 root.world.translate={10,20,30};
 RE::TESObjectCELL cell;
 RE::PlayerCharacter p{&root,&cell};
 dwl::NativeLanternLight light;
 const auto close=[](float a,float b){return std::abs(a-b)<.001f;};
 assert(!light.Sync(&p,false,0)&&added==0);
 // Regression: a missing/renamed flame shape must not leave the lantern dark.
 assert(light.Sync(&p,true,0)&&root.children==1&&added==1);
 assert(close(last->world.translate.x,26.164f)&&close(last->world.translate.z,92.681f));
 for(int pos=0;pos<3;++pos)for(int kind=0;kind<2;++kind){
  assert(light.Sync(&p,true,pos,kind)&&root.children==1);
  const auto ref=(kind==1?dwl::kNordicModelFlame:dwl::kModelFlame)[pos];
  assert(close(last->world.translate.x,10+ref.x)&&close(last->world.translate.y,20+ref.y)&&close(last->world.translate.z,30+ref.z));
 }
 sw.name="DWL_SMP_Swing";root.childBone=&sw;sw.world.translate={24,17,100};
 assert(light.Sync(&p,true,0,0)&&root.children==0&&sw.children==1);
 assert(close(last->world.translate.z,87.365f));
 sw.name="DWL_Nordic_SMP_Swing";
 assert(light.Sync(&p,true,1,1)&&root.children==0&&sw.children==1);
 assert(close(last->world.translate.z,85.238f));
 // A live skinned flame is more accurate than either fallback.
 root.childBone=&ironFlame;iron.world.translate={22,17,100};
 assert(light.Sync(&p,true,0)&&iron.children==1&&root.children==0&&sw.children==0);
 assert(last->world.translate.x==22&&last->world.translate.y==17&&last->world.translate.z==88);
 const int oldAdds=added;
 iron.world.translate={24,19,98};
 assert(light.Sync(&p,true,0,0,{440.f,.9f})&&added==oldAdds&&iron.children==1);
 assert(last->world.translate.x==24&&last->world.translate.z==86&&last->d.radius.x==440.f&&last->d.fade==.9f);
 root.childBone=&nordicFlame;nordic.world.translate={-10,31,101};
 assert(light.Sync(&p,true,2,1)&&iron.children==0&&nordic.children==1);
 assert(last->world.translate.x==-10&&last->world.translate.z==86.5f);
 nordic.world.translate={-1000,1000,1000}; // valid object, stale pose
 assert(light.Sync(&p,true,2,1)&&root.children==1&&nordic.children==0);
 nordicFlame.geometry.skinInstance.reset(); // malformed or absent skin data
 assert(light.Sync(&p,true,2,1)&&nordic.children==0&&root.children==1);
 assert(!light.Sync(&p,false,2,1)&&root.children==0&&!light.IsRegistered()&&sceneA.active==0);
 // Root/scene replacement cannot retain the last mesh or double-register.
 p.root=&nextRoot;assert(light.Sync(&p,true,1)&&nextRoot.children==1);
 cell.id=2;assert(light.Sync(&p,true,1)&&nextRoot.children==1);
 current=&sceneB;
 const int oldRemoves=removed;
 assert(light.Sync(&p,true,1)&&sceneB.active==1&&removed==oldRemoves&&nextRoot.children==1);
 light.Clear();assert(sceneB.active==0&&nextRoot.children==0);
 allowRegister=false;
 assert(!light.Sync(&p,true,1)&&nextRoot.children==0&&!light.IsRegistered());
 for(auto* e:points){std::destroy_at(e);std::free(e);}
}
