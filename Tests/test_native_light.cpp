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
 RE::NiNode root,mount,iron,nordic,nextRoot,nextSocket;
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
 root.world.translate={10,20,30};
 root.childBone=&mount;
 iron.name="SMP_renamed_IronBone";
 nordic.name="SMP_renamed_NordicBone";
 nextSocket.name="SMP_ReboundIronBone";
 RE::TESObjectCELL cell;
 RE::PlayerCharacter p{&root,&cell};
 dwl::NativeLanternLight light;
 assert(!light.Sync(&p,false,0)&&added==0);
 assert(!light.Sync(&p,true,0)&&added==0&&root.children==0);
 mount.childBone=&ironFlame;iron.world.translate={22,17,50};
 assert(light.Sync(&p,true,0)&&iron.children==1&&root.children==0&&light.IsRegistered());
 assert(last->world.translate.x==22&&last->world.translate.y==17&&last->world.translate.z==38);
 assert(last->local.translate.x==0&&last->local.translate.y==0&&last->local.translate.z==-12);
 iron.world.translate={24,19,48};
 assert(light.Sync(&p,true,0,0,{440.f,0.9f})&&allocated==1&&added==1);
 assert(last->world.translate.x==24&&last->world.translate.y==19&&last->world.translate.z==36);
 assert(last->d.radius.x==440.f&&last->d.fade==.9f);
 // Changing variants must not re-use the old model; then bind to the
 // rebuilt model's own flame point, regardless of which side it's on.
 assert(!light.Sync(&p,true,2,1)&&removed==1&&iron.children==0&&!light.IsRegistered());
 mount.childBone=&nordicFlame;nordic.world.translate={-24,13,41};
 assert(light.Sync(&p,true,2,1)&&added==2&&nordic.children==1);
 assert(last->world.translate.x==-24&&last->world.translate.z==26.5f);
 assert(!light.Sync(&p,false,2,1)&&nordic.children==0&&!light.IsRegistered());
 nextRoot.childBone=&ironFlame;p.root=&nextRoot;ironBone=&nextSocket;
 assert(light.Sync(&p,true,1)&&nextSocket.children==1);
 cell.id=2;
 assert(light.Sync(&p,true,1)&&nextSocket.children==1&&added==4);
 // Physics remapped the same skin to a different live bone.
 ironBone=&iron;iron.world.translate={-30,10,57};
 assert(light.Sync(&p,true,1)&&nextSocket.children==0&&iron.children==1);
 assert(last->world.translate.x==-30&&last->world.translate.z==45);
 ironBone=&nextSocket;
 current=&sceneB;
 const int oldRemoves=removed;
 assert(light.Sync(&p,true,1)&&sceneB.active==1&&removed==oldRemoves&&nextSocket.children==1);
 // If Skyrim replaced the scene, it owns the old scene queue.
 light.Clear();assert(sceneB.active==0&&nextSocket.children==0&&!light.IsRegistered());
 allowRegister=false;
 assert(!light.Sync(&p,true,1)&&nextSocket.children==0&&!light.IsRegistered());
 for(auto* e:points){std::destroy_at(e);std::free(e);}
}
