#include "VisibleLanternFlame.h"
#include <cassert>
#include <iostream>
static RE::NiNode ironTemplate,nordicTemplate;
static bool assetAvailable=true;
static int loads=0;
std::uintptr_t REL::resolve(int id){
 assert(id==74040);
 return reinterpret_cast<std::uintptr_t>(+[](const char* path,RE::NiPointer<RE::NiNode>& out,const dwl::flame_model::LoadArgs& args)->std::uint32_t{
  assert(args.postProcess&&args.textureLoadLevel==3);
  ++loads;
  if(!assetAvailable)return 1;
  const std::string m(path);
  if(m=="DWL\\Ignition\\InnerFlameIron.nif")out.reset(&ironTemplate);
  else if(m=="DWL\\Ignition\\InnerFlameNordic.nif")out.reset(&nordicTemplate);
  else assert(false);
  return 0;
 });
}
int main(){
 RE::NiNode root,alternativeRoot,partRoot,swing,otherSwing;
 RE::BSGeometry body;
 RE::BipedAnim biped;
 RE::TESObjectARMO item;
 RE::TESObjectARMA addon;
 RE::TESObjectCELL cell;
 RE::PlayerCharacter actor{&root,&cell,&biped};
 dwl::VisibleLanternFlame f;
 assert(!f.Sync(&actor,false,0,&item,&addon)&&loads==0);
 assert(!f.Sync(&actor,true,0,&item,&addon)&&loads==0&&root.children==0); // no actor offset
 body.name="DWL_Test_Wick";partRoot.childBone=&body;
 biped.objects[0].addon=&addon;biped.objects[0].partClone.reset(&partRoot);
 RE::NiAVObject* bone=&swing;
 RE::NiTransform rendered{{47,23,90}};
 const RE::NiTransform* renderedPointer=&rendered;
 RE::NiSkinData::BoneData bind{{{-10,-15,-70}}};
 RE::NiSkinData skinData{1,&bind};RE::NiSkinInstance skin{&bone,RE::NiPointer<RE::NiSkinData>(&skinData),&renderedPointer};
 body.geometry.skinInstance.reset(&skin);
 body.model.modelBound.center={10,15,60};
 auto m=dwl::ResolveWornFlameMount(&actor,0,&item,&addon);
 assert(m.bone==&swing&&m.drawPose==&rendered);
 assert(std::abs(m.center.z+8.18f)<.0001f&&m.center.x==0&&m.center.y==0);
 // Scene root animation differs from the renderer/SMP pose.
 assert(std::abs(((*m.drawPose)*m.center).z-81.82f)<.0001f);
 assetAvailable=false;
 assert(!f.Sync(&actor,true,0,&item,&addon)&&loads==1&&swing.children==0);
 assert(!f.Sync(&actor,true,0,&item,&addon)&&loads==1);
 f.Clear();assetAvailable=true;
 assert(f.Sync(&actor,true,0,&item,&addon)&&loads==2&&swing.children==1&&root.children==0);
 assert(f.Sync(&actor,true,0,&item,&addon)&&loads==2&&swing.children==1);
 bone=&otherSwing;assert(f.Sync(&actor,true,0,&item,&addon)&&swing.children==0&&otherSwing.children==1);
 body.name="DWL_Nordic_Body";
 body.model.modelBound.center={10,15,62.1382f};
 assert(f.Sync(&actor,true,1,&item,&addon)&&otherSwing.children==1&&loads==3);
 auto n=dwl::ResolveWornFlameMount(&actor,1,&item,&addon);
 assert(std::abs(n.center.z+9.4456f)<.0001f);
 biped.objects[0].partClone.reset();actor.root=&alternativeRoot;
 assert(!f.Sync(&actor,true,1,&item,&addon)&&otherSwing.children==0&&alternativeRoot.children==0);
 std::cout<<"PASS: no external actor-root fallback, worn add-on skin, rendered world matrix, both cages, remount, hide.\n";
}
