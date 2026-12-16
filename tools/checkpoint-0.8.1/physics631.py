from pathlib import Path
p=Path('Source/RigidHeldDisplay.h');s=p.read_text()
s=s.replace(' struct SavedVisual',' struct BoundSkin{RE::NiPointer<RE::NiSkinInstance> skin,source;RE::NiPointer<RE::NiAVObject> root;};\n std::vector<BoundSkin> boundSkins;\n bool physics=false;\n struct SavedVisual',1)
s=s.replace('Asset(int family,unsigned part){','Asset(int family,unsigned part,RE::NiPointer<RE::NiNode>* cached=nullptr){')
s=s.replace('(part?"\\\\Display_Swing.nif":"\\\\Display_Anchor.nif")','(part==2?"\\\\Display_Physics.nif":part?"\\\\Display_Swing.nif":"\\\\Display_Anchor.nif")')
s=s.replace('  if(!n||n==model.get()||n->parent)return {};\n  return RE::NiPointer<RE::NiNode>{n};','  if(!n||n==model.get()||n->parent)return {};\n  if(cached)*cached=model;\n  return RE::NiPointer<RE::NiNode>{n};')
idx=s.index(' static void CountCovered')
s=s[:idx]+''' static RE::NiSkinInstance* Skin(RE::NiAVObject* object){
  auto* geometry=object?object->AsGeometry():nullptr;
  return geometry?geometry->GetGeometryRuntimeData().skinInstance.get():nullptr;
 }
 static bool BindPhysics(RE::NiNode* preview,RE::NiNode* model,RE::NiAVObject* originalArmor,
  RE::NiAVObject* playerRoot,RE::NiNode* swing,RE::NiAVObject*& flame,
  std::vector<SavedVisual>& originals,std::vector<BoundSkin>& skins){
  if(!preview||!model||preview->GetAppCulled())return false;
  unsigned bodies=0;
  const auto inspect=[&](auto&& visit,RE::NiAVObject* obj,unsigned depth)->bool{
   if(!obj)return true;
   if(depth>16)return false;
   if(auto* node=obj->AsNode()){
    for(const auto& child:node->GetChildren())if(!visit(visit,child.get(),depth+1))return false;
    return true;
   }
   auto* proxy=Skin(obj);
   const char* id=obj->name.c_str();
   if(!proxy||!id||skins.size()>=16)return false;
   const bool isFlame=std::string_view(id)=="DWL_RenderEmbeddedFlame";
   if(isFlame){if(flame||!obj->GetAppCulled())return false;flame=obj;}
   else{if(obj->GetAppCulled())return false;++bodies;}
   auto* source=originalArmor->GetObjectByName(isFlame?RE::BSFixedString("DWL_Held_EmbeddedFlame"):obj->name);
   auto* previous=Skin(source);
   auto* cached=Skin(model->GetObjectByName(obj->name));
   const auto one=[](const auto* x){return x&&x->skinData&&x->skinPartition&&x->skinData->bones==1&&x->bones&&x->boneWorldTransforms;};
   if(!source||!Under(source,originalArmor)||!one(proxy)||!one(previous)||!cached||
      proxy==previous||proxy==cached||proxy->bones==previous->bones||proxy->bones==cached->bones||
      proxy->boneWorldTransforms==previous->boneWorldTransforms||proxy->boneWorldTransforms==cached->boneWorldTransforms||
      previous->bones[0]!=swing||previous->boneWorldTransforms[0]!=&swing->world||
      !Under(previous->rootParent,playerRoot))return false;
   const std::array<void*,3> own{proxy->boneMatrices,proxy->prevBoneMatrices,proxy->skinToWorldWorldToSkinMatrix};
   for(const auto* x:{cached,previous})for(auto* ptr:own)
    if(ptr&&(ptr==x->boneMatrices||ptr==x->prevBoneMatrices||ptr==x->skinToWorldWorldToSkinMatrix))return false;
   if(std::any_of(originals.begin(),originals.end(),[&](const auto& x){return x.object.get()==source;}))return false;
   // Only the detached, independently cloned display skin is changed.
   // The original FSMP skin, original bone and cached NIF stay untouched.
   proxy->bones[0]=swing;
   proxy->boneWorldTransforms[0]=previous->boneWorldTransforms[0];
   proxy->rootParent=previous->rootParent;
   originals.push_back({RE::NiPointer<RE::NiAVObject>{source},source->GetAppCulled(),isFlame});
   skins.push_back({RE::NiPointer<RE::NiSkinInstance>{proxy},RE::NiPointer<RE::NiSkinInstance>{previous},RE::NiPointer<RE::NiAVObject>{previous->rootParent}});
   return true;
  };
  return inspect(inspect,preview,0)&&flame&&bodies>0;
 }
 static bool StillBound(const std::vector<BoundSkin>& skins,RE::NiNode* swing){
  return !skins.empty()&&swing&&std::all_of(skins.begin(),skins.end(),[&](const auto& x){
   return x.skin&&x.source&&x.root&&x.skin->bones&&x.source->bones&&x.skin->boneWorldTransforms&&x.source->boneWorldTransforms&&
    x.skin->bones[0]==swing&&x.source->bones[0]==swing&&x.skin->boneWorldTransforms[0]==&swing->world&&
    x.source->boneWorldTransforms[0]==&swing->world&&x.skin->rootParent==x.root.get()&&x.source->rootParent==x.root.get();
  });
 }
'''+s[idx:]
s=s.replace(' enum class Status { Off, Waiting, Active, Fallback };',' enum class Status { Off, Waiting, Active, Fallback, Physics };\n static constexpr bool InUse(Status s){return s==Status::Active||s==Status::Physics;}')
s=s.replace('  oldShapes.clear();original.reset();proxyFlame.reset();currentFamily=-1;', '  oldShapes.clear();boundSkins.clear();physics=false;original.reset();proxyFlame.reset();currentFamily=-1;')
s=s.replace('  if(!clone||original.get()!=clone)return {};','  if(physics||!clone||original.get()!=clone)return {};')
s=s.replace('''  return Refresh(visuals[0].get(),parents[0].get(),sockets[0].get())&&
         Refresh(visuals[1].get(),parents[1].get(),sockets[1].get());''','''  return Refresh(visuals[0].get(),parents[0].get(),sockets[0].get())&&
    (physics?StillBound(boundSkins,sockets[1].get()):Refresh(visuals[1].get(),parents[1].get(),sockets[1].get()));''')
s=s.replace('''   if(!Refresh(visuals[0].get(),anchorParent,anchor)||!Refresh(visuals[1].get(),swingParent,swing)){Clear(original.get()==armor,lit);return Status::Fallback;}''','''   if(!Sample(actorRoot)){Clear(original.get()==armor,lit);return Status::Fallback;}''')
s=s.replace('   return Status::Active;\n  }','   return physics?Status::Physics:Status::Active;\n  }',1)
a=s.index('  auto a=Asset(family,0),s=Asset(family,1);');b=s.index('  proxyFlame.reset(foundFlame);',a)
s=s[:a]+'''  auto a=Asset(family,0);
  if(!a)return Status::Fallback;
  std::vector<SavedVisual> checked;
  RE::NiAVObject* foundFlame=nullptr;
  if(!Validate(a.get(),armor,anchor,false,checked,foundFlame))return Status::Fallback;
  const auto anchorShapes=checked;
  RE::NiPointer<RE::NiNode> cachedPhysics;
  auto s=Asset(family,2,&cachedPhysics);
  std::vector<BoundSkin> bound;
  bool sameFrame=s&&BindPhysics(s.get(),cachedPhysics.get(),armor,actorRoot,swing,foundFlame,checked,bound);
  auto attach=[&](bool nativeSkin){
   unsigned bodies=0;bool valid=true;CountCovered(armor,checked,0,bodies,valid);
   if(!valid||bodies!=checked.size()||!s||!foundFlame)return false;
   anchorParent->AttachChild(a.get(),true);
   swingParent->AttachChild(s.get(),true);
   if(a->parent!=anchorParent||s->parent!=swingParent||!Refresh(a.get(),anchorParent,anchor)||
      !Refresh(s.get(),swingParent,nativeSkin?swingParent:swing)||(nativeSkin&&!StillBound(bound,swing))){
    Detach(a.get(),anchorParent);Detach(s.get(),swingParent);return false;
   }
   return true;
  };
  if(!sameFrame||!attach(true)){
   // No modification of original visibility until one whole path succeeds.
   sameFrame=false;s.reset();bound.clear();checked=anchorShapes;foundFlame=nullptr;
   s=Asset(family,1);
   if(!Validate(s.get(),armor,swing,true,checked,foundFlame)||!attach(false))return Status::Fallback;
  }
  physics=sameFrame;boundSkins=std::move(bound);
'''+s[b:]
s=s.replace('  return Status::Active;\n }\n};','  return physics?Status::Physics:Status::Active;\n }\n};')
assert 'Display_Physics.nif' in s;p.write_text(s)
p=Path('Source/Plugin.cpp');s=p.read_text()
s=s.replace('rigidStatus.load()==RigidHeldDisplay::Status::Active','RigidHeldDisplay::InUse(rigidStatus.load())')
s=s.replace('''const char* bodyStates[]={"Original equipment renderer","Waiting for verified held rig","Independent hand lantern renderer active","Original renderer fallback"};''','''const char* bodyStates[]={"Original equipment renderer","Waiting for verified held rig","Independent hand lantern renderer: compatibility mode","Original renderer fallback","Independent hand lantern renderer: live HDT-SMP"};''')
p.write_text(s)
