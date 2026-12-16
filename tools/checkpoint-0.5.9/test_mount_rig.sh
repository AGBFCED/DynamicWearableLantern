#!/usr/bin/env bash
set -euo pipefail
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
cat > "$work/test.cpp" <<'CPP'
#include <cassert>
#include <cmath>
#include <cstring>
#include <map>
#include <string>
namespace RE {
using BSFixedString=std::string;
struct NiPoint3 {float x{},y{},z{};};
struct NiMatrix3 {float entry[3][3]={{1,0,0},{0,1,0},{0,0,1}};};
struct NiTransform {
 NiMatrix3 rotate;NiPoint3 translate;float scale{1};
 NiPoint3 operator*(NiPoint3 p) const {
  float in[3]={p.x,p.y,p.z},out[3]={translate.x,translate.y,translate.z};
  for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)out[i]+=scale*rotate.entry[i][j]*in[j];
  return {out[0],out[1],out[2]};
 }
 NiTransform operator*(const NiTransform& b) const {
  NiTransform q;q.scale=scale*b.scale;q.translate=(*this)*b.translate;
  for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j){q.rotate.entry[i][j]=0;for(unsigned k=0;k<3;++k)q.rotate.entry[i][j]+=rotate.entry[i][k]*b.rotate.entry[k][j];}
  return q;
 }
 NiTransform Invert() const {
  NiTransform q;q.scale=1/scale;
  for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)q.rotate.entry[i][j]=rotate.entry[j][i];
  q.translate=q*NiPoint3{-translate.x,-translate.y,-translate.z};return q;
 }
};
struct NiUpdateData{}; struct NiNode; struct Geometry;
template<class T>struct Pointer {T* p{};T* get() const{return p;}T* operator->()const{return p;}explicit operator bool()const{return p;}};
struct NiAVObject {
 NiNode* parent{}; BSFixedString name;NiTransform local,world;unsigned updates{};
 std::map<BSFixedString,NiAVObject*> lookup;
 virtual NiNode* AsNode(){return nullptr;}
 virtual Geometry* AsGeometry(){return nullptr;}
 virtual void UpdateWorldData(NiUpdateData*);
 NiAVObject* GetObjectByName(const BSFixedString& n){auto it=lookup.find(n);return it==lookup.end()?nullptr:it->second;}
};
struct NiNode:NiAVObject {NiNode* AsNode() override{return this;}};
void NiAVObject::UpdateWorldData(NiUpdateData*) {++updates;world=parent?parent->world*local:local;}
struct SkinData{int bones{1};};
struct SkinInstance{NiAVObject** bones{};SkinData* skinData{};};
struct Geometry:NiAVObject {
 struct RD{Pointer<SkinInstance> skinInstance;}; RD rd;
 Geometry* AsGeometry()override{return this;}
 const RD& GetGeometryRuntimeData()const{return rd;}
};
struct TESObjectARMO {}; struct TESObjectARMA{};
struct BIP {const TESObjectARMO* item{};const TESObjectARMA* addon{};Pointer<NiAVObject> partClone;};
struct Biped{BIP objects[2];};
struct PlayerCharacter{Pointer<Biped> b;const auto& GetBiped(bool)const{return b;}};
}
namespace dwl {inline constexpr auto ironFlameName="DWL_Iron_EmbeddedFlame056";inline constexpr auto nordicFlameName="DWL_Nordic_EmbeddedFlame056";}
CPP
sed '/^#pragma once$/d; /#include "NativeLanternLight.h"/d' Source/MountPlacement.h >> "$work/test.cpp"
cat >> "$work/test.cpp" <<'CPP'
int main(){
 using namespace RE;using namespace dwl;
 NiNode pelvis,anchor,swing,unrelated;pelvis.name="NPC Pelvis [Pelv]";pelvis.world.translate={80,120,6};
 anchor.parent=swing.parent=&pelvis;NiAVObject clipRoot;Geometry clip,flame;
 SkinData sd;NiAVObject* aa=&anchor,*ss=&swing;
 SkinInstance sa{&aa,&sd},sb{&ss,&sd};clip.rd.skinInstance={&sa};flame.rd.skinInstance={&sb};
 clipRoot.lookup={{"DWL_Test_BeltClip",&clip},{ironFlameName,&flame},{"DWL_Nordic_BeltClip",&clip},{nordicFlameName,&flame}};
 TESObjectARMO armor,other;TESObjectARMA addon,otherAddon;
 Biped b; b.objects[0]={&armor,&addon,{&clipRoot}};b.objects[1]={&other,&otherAddon,{&unrelated}};
 PlayerCharacter actor{{&b}};
 NiTransform sway;sway.translate={.3f,-.4f,.2f};
 for(int kind=0;kind<2;++kind)for(int from=0;from<3;++from)for(int to=0;to<3;++to){
  anchor.local=MountPose(from);swing.local=anchor.local*sway;
  anchor.UpdateWorldData(nullptr);swing.UpdateWorldData(nullptr);
  if(from!=to)assert(!ApplyLiveMount(&actor,&armor,&addon,kind,to,false));
  assert(ApplyLiveMount(&actor,&armor,&addon,kind,to,true));
  assert(ApplyLiveMount(&actor,&armor,&addon,kind,to,false));
  assert(SameMountPose(anchor.local,MountPose(to)));
  assert(SameMountPose(anchor.local.Invert()*swing.local,sway));
  assert(unrelated.updates==0&&b.objects[1].item==&other);
 }
 const auto old=anchor.local;auto count=anchor.updates;
 assert(!ApplyLiveMount(&actor,&armor,&otherAddon,0,0,true));
 assert(!ApplyLiveMount(&actor,&other,&addon,0,0,true));
 swing.parent=&unrelated;
 assert(!ApplyLiveMount(&actor,&armor,&addon,0,0,true));
 assert(anchor.updates==count&&SameMountPose(old,anchor.local));
 swing.parent=&pelvis;anchor.local.translate.x+=3.f;
 assert(!ApplyLiveMount(&actor,&armor,&addon,0,0,true));
 assert(anchor.updates==count);
}
CPP
c++ -std=c++20 -Wall -Wextra -Werror "$work/test.cpp" -o "$work/test"
"$work/test"
echo 'PASS: both lantern rigs, all position pairs, relative sway, worn clone and safety guards'
