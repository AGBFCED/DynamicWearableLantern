from pathlib import Path
import sys,struct,hashlib,zipfile
s=Path(sys.argv[1]); oldzip=Path(sys.argv[2]); outesp=Path(sys.argv[3])
dry=len(sys.argv)>4 and sys.argv[4]=='dry'
def edit(name,ops):
 p=s/name
 d=p.read_text(encoding="utf-8")
 for a,b in ops:
  assert d.count(a)==1,(name,a[:80],d.count(a))
  d=d.replace(a,b)
 if not dry:p.write_text(d,encoding='utf-8')
 return d
def new(name,content):
 if not dry:(s/name).write_text(content,encoding='utf-8')

new('HeldLantern.h',r'''#pragma once
#include "State.h"
#include <cstdint>
namespace dwl {
inline constexpr std::uint32_t kHeldArmorLocal=0x830,kHeldAddonLocal=0x838;
// Encodes presentation separately; Session remains the same shared tank.
constexpr bool IsHeldKind(int id){return id>=kLanternKinds&&id<2*kLanternKinds;}
constexpr int HeldFamily(int id){return IsHeldKind(id)?id-kLanternKinds:id;}
constexpr bool ValidPresentation(int id){return ValidLanternKind(HeldFamily(id));}
constexpr std::uint32_t PresentationArmor(int id){
 return ValidPresentation(id)?(IsHeldKind(id)?kHeldArmorLocal+HeldFamily(id):lanternFamilies[id].armor):0u;
}
constexpr std::uint32_t PresentationAddon(int id){
 return ValidPresentation(id)?(IsHeldKind(id)?kHeldAddonLocal+HeldFamily(id):lanternFamilies[id].addon):0u;
}
constexpr int PresentationRig(int id){return IsHeldKind(id)?2:LanternRig(id);}
constexpr int kHeldArmPosition=3;
}
''')
new('HeldMotion.h',r'''#pragma once
#include "LanternArms.h"
namespace dwl {
inline Q HeldAxis(unsigned axis,float angle){
 Q q{};q.w=std::cos(angle*.5f);
 const float v=std::sin(angle*.5f);
 if(axis==0)q.x=v;else if(axis==1)q.y=v;else q.z=v;
 return q;
}
inline Q HeldMul(Q p,Q q){
 return Unit({p.w*q.x+p.x*q.w+p.y*q.z-p.z*q.y,
  p.w*q.y-p.x*q.z+p.y*q.w+p.z*q.x,
  p.w*q.z+p.x*q.y-p.y*q.x+p.z*q.w,
  p.w*q.w-p.x*q.x-p.y*q.y-p.z*q.z});
}
// Small additive left-arm arc; it never replaces locomotion or writes the
// right-arm chain. Neutral endpoints release the underlying animation.
inline M OverlayHeldArm(const M& base,std::size_t joint,MotionVerb verb,float t,bool held){
 if(joint>2)return base;
 const float hold[3]={.24f,.48f,-.14f};
 const float motion[4][3]={{-.11f,-.31f,.14f},{-.16f,-.37f,.19f},
  {.09f,.31f,-.20f},{.12f,.23f,.22f}};
 const float wave=ArmEnvelope(t);
 const float keep=held?(verb==MotionVerb::Equip?Ease(t/.65f):1.f):0.f;
 const float linger=(!held&&verb==MotionVerb::Unequip&&t>0.f&&t<1.f)?(1.f-Ease(t)):0.f;
 const unsigned v=static_cast<unsigned>(verb);
 const float turn=(keep+linger)*hold[joint]+(v<4?motion[v][joint]*wave:0.f);
 if(std::abs(turn)<.0001f)return base;
 return ToM(HeldMul(ToQ(base),HeldAxis(joint==1?2u:1u,turn)));
}
}
''')

edit('LiveArmOverlay.h',[
('#include "LanternArms.h"','#include "LanternArms.h"\n#include "HeldLantern.h"\n#include "HeldMotion.h"'),
('inline std::atomic_bool live{false};','inline std::atomic_bool live{false},holdLive{false};\ninline std::atomic<std::shared_ptr<const Gesture>> holdPose;'),
(''' if(!live.load(std::memory_order_relaxed)||inside==node){next();return;}
 auto gesture=current.load(std::memory_order_acquire);
 if(!gesture){next();return;}
 const auto found=std::find(gesture->chain.begin(),gesture->chain.end(),node);
 if(found==gesture->chain.end()){next();return;}
 const auto now=Clock::now();
 const float t=std::chrono::duration<float,std::milli>(now-gesture->start).count()/MotionMs(gesture->verb);
 if(t<=0.f||t>=1.f){next();return;}''',''' if((!live.load(std::memory_order_relaxed)&&!holdLive.load(std::memory_order_relaxed))||inside==node){next();return;}
 auto gesture=current.load(std::memory_order_acquire);
 auto hold=holdPose.load(std::memory_order_acquire);
 const auto locate=[node](const auto& g){if(!g)return -1;
  const auto found=std::find(g->chain.begin(),g->chain.end(),node);
  return found==g->chain.end()?-1:static_cast<int>(found-g->chain.begin());
 };
 const int g=locate(gesture),h=locate(hold);
 if(g<0&&h<0){next();return;}
 const auto now=Clock::now();
 const float t=g<0?0.f:std::chrono::duration<float,std::milli>(now-gesture->start).count()/MotionMs(gesture->verb);
 const bool staged=g>=0&&t>0.f&&t<1.f;
 if(!staged&&h<0){next();return;}'''),
(' const auto rotation=OverlayArm(m,gesture->position,gesture->verb,found-gesture->chain.begin(),t);',''' const bool held=(!staged||gesture->position==kHeldArmPosition);
 const auto rotation=held?OverlayHeldArm(m,staged?g:h,staged?gesture->verb:MotionVerb::Ignite,staged?t:0.f,h>=0):
   OverlayArm(m,gesture->position,gesture->verb,g,t);'''),
('inline bool Begin(RE::NiAVObject* root,int position,MotionVerb verb,Clock::time_point now){\n if(!installed||!root||Active())return false;\n Gesture g{root,{},now,position,verb};\n const auto& names=ArticulatedArm(position);',
 '''inline bool ResolveChain(Gesture& g){
 const auto& names=g.position==kHeldArmPosition?LeftArmNames:ArticulatedArm(g.position);
 auto* root=g.root;'''),
(' if(g.chain[0]==g.chain[1]||g.chain[1]==g.chain[2]||g.chain[0]==g.chain[2])return false;\n current.store',
''' return g.chain[0]!=g.chain[1]&&g.chain[1]!=g.chain[2]&&g.chain[0]!=g.chain[2];
}
inline void SetHold(RE::NiAVObject* root,bool enabled){
 if(!enabled||!installed||!root){
  holdLive.store(false,std::memory_order_release);
  holdPose.store({},std::memory_order_release);return;
 }
 auto currentHold=holdPose.load(std::memory_order_acquire);
 if(currentHold&&currentHold->root==root)return;
 Gesture g{root,{},Clock::now(),kHeldArmPosition,MotionVerb::Ignite};
 if(!ResolveChain(g)){SetHold(nullptr,false);return;}
 holdPose.store(std::make_shared<const Gesture>(g),std::memory_order_release);
 holdLive.store(true,std::memory_order_release);
}
inline bool Begin(RE::NiAVObject* root,int position,MotionVerb verb,Clock::time_point now){
 if(!installed||!root||Active())return false;
 Gesture g{root,{},now,position,verb};
 if(!ResolveChain(g))return false;
 current.store''')])

edit('EmbeddedFlame.h',[
('#include "State.h"','#include "State.h"\n#include "HeldLantern.h"'),
('inline constexpr auto nordicFlameName = "DWL_Nordic_EmbeddedFlame056";','inline constexpr auto nordicFlameName = "DWL_Nordic_EmbeddedFlame056";\ninline constexpr auto heldFlameName = "DWL_Held_EmbeddedFlame";'),
(' if(n.find(nordicFlameName)!=n.npos)return 1;',' if(n.find(nordicFlameName)!=n.npos)return 1;\n if(n.find(heldFlameName)!=n.npos)return 2;'),
('  const int rig=LanternRig(kind);','  const int rig=PresentationRig(kind);'),
('inline EmbeddedFlameResult SyncEmbeddedFlame(','''inline RE::NiAVObject* FindHeldClone(RE::PlayerCharacter* actor,RE::TESObjectARMO* armor,RE::TESObjectARMA* addon){
 if(!actor||!armor||!addon)return nullptr;
 const auto& biped=actor->GetBiped(false);
 if(!biped)return nullptr;
 for(const auto& part:biped->objects){
  if(part.partClone&&part.item==armor&&part.addon==addon)return part.partClone.get();
 }
 return nullptr;
}
inline EmbeddedFlameResult SyncEmbeddedFlame('''),
('  if(!pass.selected)ScanEmbedded(actor->Get3D(first),kind,lit,pass);','  if(!pass.selected&&!IsHeldKind(kind))ScanEmbedded(actor->Get3D(first),kind,lit,pass);')])

edit('NativeLanternLight.h',[
(' const int rig=LanternRig(kind);\n if(!root||rig<0)return nullptr;',' const int rig=PresentationRig(kind);\n if(!root||rig<0)return nullptr;\n if(rig==2){\n  static const RE::BSFixedString held(heldFlameName);\n  if(auto* object=root->GetObjectByName(held))return object->AsGeometry();\n  return nullptr;\n }'),
('struct LightOffset {float x,y,z;};','''inline bool IsVerifiedLeftMount(RE::NiNode* bone){
 bool shield=false,left=false;
 for(unsigned depth=0;bone&&depth<24;++depth){
  const char* label=bone->name.c_str();
  const std::string_view name=label?label:"";
  if(name=="NPC R Hand [RHnd]"||name=="NPC R Forearm [RLar]"||name=="NPC R UpperArm [RUar]")return false;
  shield|=name=="SHIELD";
  left|=name=="NPC L Hand [LHnd]"||name=="NPC L Forearm [LLar]"||name=="NPC L UpperArm [LUar]";
  bone=bone->parent;
 }
 return shield&&left;
}
struct LightOffset {float x,y,z;};'''),
(' bool Sync(RE::PlayerCharacter* actor,bool on,int pos,int kind=0,LightTuning tuning={}){',' bool Sync(RE::PlayerCharacter* actor,bool on,int pos,int kind=0,LightTuning tuning={},RE::NiAVObject* heldClone=nullptr){'),
('  const auto mount=ResolveFlameMount(root,kind,pos);','''  FlameMount mount{};
  if(IsHeldKind(kind)){
   // No waist or actor-origin fallback for a held item: fail dark until the
   // exact shield clone and its actual skinned flame have loaded.
   static const RE::BSFixedString hand("NPC L Hand [LHnd]");
   auto* location=root->GetObjectByName(hand);
   if(location&&heldClone){
    const auto candidate=FindFlameMount(heldClone,kind);
    if(IsVerifiedLeftMount(candidate.bone)&&PlausibleFlameMount(candidate,location->world.translate))mount=candidate;
   }
  }else mount=ResolveFlameMount(root,kind,pos);'''),
('  const auto tint=LanternTint(kind);','  const auto tint=LanternTint(HeldFamily(kind));')])

edit('Plugin.cpp',[
('#include "EmbeddedFlame.h"','#include "EmbeddedFlame.h"\n#include "HeldLantern.h"'),
('struct GearGesture {MotionVerb verb;int kind;Clock::time_point earliest,expires;};','struct GearGesture {MotionVerb verb;int kind;bool held;Clock::time_point earliest,expires;};'),
(' if(!player)return -1;\n for(int kind=0;kind<kLanternKinds;++kind){',''' if(!player)return -1;
 for(int kind=kLanternKinds;kind<2*kLanternKinds;++kind){
  if(auto* armor=Form<RE::TESObjectARMO>(PresentationArmor(kind));armor&&player->GetWornArmor(armor->GetFormID())==armor){
   auto* clone=FindHeldClone(player,armor,Form<RE::TESObjectARMA>(PresentationAddon(kind)));
   if(clone&&IsVerifiedLeftMount(FindFlameMount(clone,kind).bone))return kind;
  }
 }
 for(int kind=0;kind<kLanternKinds;++kind){'''),
(' if(worn<0){needsRefresh=false;mountAttemptKind=-1;mountFeedback=MountFeedback::Unworn;return;}',' if(worn<0||IsHeldKind(worn)){needsRefresh=false;mountAttemptKind=-1;mountFeedback=MountFeedback::Unworn;return;}'),
('bool StartArmMotion(RE::PlayerCharacter* actor,int position,MotionVerb verb){\n return AnimSafe(actor)&&livearm::Begin(actor->Get3D(false),position,verb,Clock::now());',
'''bool StartArmMotion(RE::PlayerCharacter* actor,int position,MotionVerb verb,bool held=false){
 return AnimSafe(actor)&&livearm::Begin(actor->Get3D(false),held||IsHeldKind(WornLantern(actor))?kHeldArmPosition:position,verb,Clock::now());'''),
('  for(const auto& family:lanternFamilies){\n   if(auto* armor=Form<RE::TESObjectARMO>(family.armor);armor&&armor->GetFormID()==e->baseObject){',
'''  for(int id=0;id<2*kLanternKinds;++id){
   if(auto* armor=Form<RE::TESObjectARMO>(PresentationArmor(id));armor&&armor->GetFormID()==e->baseObject){'''),
(''' nativeLightActive=nativeLight.Sync(actor,snapshot.lit&&kind>=0,snapshot.config.position,kind,
    ComputeLightSettings(snapshot.config,snapshot.fuel));''',''' auto* clone=IsHeldKind(kind)?FindHeldClone(actor,Form<RE::TESObjectARMO>(PresentationArmor(kind)),
  Form<RE::TESObjectARMA>(PresentationAddon(kind))):nullptr;
 nativeLightActive=nativeLight.Sync(actor,snapshot.lit&&kind>=0,snapshot.config.position,kind,
    ComputeLightSettings(snapshot.config,snapshot.fuel),clone);'''),
(''' const auto result=SyncEmbeddedFlame(actor,kind,lit,
  ValidLanternKind(kind)?Form<RE::TESObjectARMO>(lanternFamilies[kind].armor):nullptr,
  ValidLanternKind(kind)?Form<RE::TESObjectARMA>(lanternFamilies[kind].addon):nullptr);''',''' if(IsHeldKind(kind)&&actor){
  // Clear other DWL flame shapes in this actor's worn 3D before showing
  // the selected held clone. No native torch and no second oil/light.
  EmbeddedFlameResult cleared;
  const auto hide=[&](bool first){
   if(const auto& biped=actor->GetBiped(first);biped)
    for(const auto& part:biped->objects)if(part.partClone)ScanEmbedded(part.partClone.get(),-1,false,cleared);
   ScanEmbedded(actor->Get3D(first),-1,false,cleared);
  };
  hide(false);
  if(auto* first=actor->Get3D(true);first&&first!=actor->Get3D(false))hide(true);
 }
 const auto result=SyncEmbeddedFlame(actor,kind,lit,
  ValidPresentation(kind)?Form<RE::TESObjectARMO>(PresentationArmor(kind)):nullptr,
  ValidPresentation(kind)?Form<RE::TESObjectARMA>(PresentationAddon(kind)):nullptr);'''),
('  livearm::Cancel();deferredToggle=false;\n  auto* ui=', '  livearm::Cancel();livearm::SetHold(nullptr,false);deferredToggle=false;\n  auto* ui='),
(' const bool switched=kind>=0&&previous>=0&&modelChanged;',' const bool switched=kind>=0&&previous>=0&&modelChanged;\n const bool sameLanternTransfer=switched&&HeldFamily(kind)==HeldFamily(previous);'),
('   gearGesture=GearGesture{*gearVerb,kind,now+settle,now+std::chrono::milliseconds(1300)};',
 '   gearGesture=GearGesture{*gearVerb,kind,IsHeldKind(kind)||(*gearVerb==MotionVerb::Unequip&&IsHeldKind(previous)),now+settle,now+std::chrono::milliseconds(1300)};'),
('  if((switched||(!worn&&equipped))&&state.lit){state.lit=false;}','  if(((switched&&!sameLanternTransfer)||(!worn&&equipped))&&state.lit){state.lit=false;}'),
(' livearm::Maintain(p->Get3D(false),AnimSafe(p),now);',' livearm::Maintain(p->Get3D(false),AnimSafe(p),now);\n livearm::SetHold(p->Get3D(false),IsHeldKind(kind)&&AnimSafe(p));'),
('   StartArmMotion(p,position,cue.verb);','   StartArmMotion(p,position,cue.verb,cue.held);'),
(' FlushSettings(true);previewHud=false;',' FlushSettings(true);previewHud=false;livearm::SetHold(nullptr,false);'),
(' TextUnformatted("Buy Lantern Oil at general-goods stores or craft it at a forge.");',''' TextUnformatted("Buy Lantern Oil at general-goods stores or craft it at a forge.");
 if(Form<RE::TESObjectARMO>(kHeldArmorLocal))
  TextUnformatted("Experimental: craft a hand lantern at a forge. Uses the left shield slot and the same fuel.");''')])

P=lambda f,*a:struct.pack('<'+f,*a)
U=lambda f,b,i=0:struct.unpack_from('<'+f,b,i)
Z=lambda s:s.encode('utf8')+b'\0'
S=lambda i:0x01000000|i
def fields(r):
 i=24
 while i<len(r):
  k,n=U('4sH',r,i);i+=6
  assert i+n<=len(r) and k!=b'XXXX'
  yield k,r[i:i+n];i+=n
def record(r,num,fs,flags=None):
 payload=b''.join(P('4sH',k,len(v))+v for k,v in fs)
 return r[:4]+P('I',len(payload))+(r[8:12] if flags is None else P('I',flags))+P('I',num)+r[16:24]+payload
def replace(r,n,ed):
 return record(r,n,((k,ed.get(k,v)) for k,v in fields(r)))
with zipfile.ZipFile(oldzip) as z:b=z.read('DynamicWearableLantern.esp')
p=24+U('I',b,4)[0];header=b[:p];groups=[];old={}
while p<len(b):
 g=b[p:p+24]; assert g[:4]==b'GRUP' and U('I',g,12)==(0,)
 end=p+U('I',g,4)[0];p+=24;rr=[]
 while p<end:
  n,f=U('I4xI',b,p+4);r=b[p:p+24+n];assert r[:4]==g[8:12] and f not in old
  old[f]=r;rr.append(r);p+=24+n
 assert p==end;groups.append((g,rr))
assert [v for k,v in fields(header) if k==b'MAST']==[Z('Skyrim.esm')]
kindnames=['Imperial','Nordic','Dunmer','Altmer','Dwemer','Khajiit','Argonian']
newforms={}
for i,race in enumerate(kindnames):
 a,d,c=S(0x830+i),S(0x838+i),S(0x840+i)
 waist,aa,recipe=[S(x) for x in [ [0x801,0x813,*range(0x820,0x825)][i], [0x800,0x812,*range(0x825,0x82a)][i],[0x816,0x814,*range(0x82a,0x82f)][i]]]
 assert not any(j in old or j in newforms for j in (a,d,c))
 src=old[waist]; ar=old[aa]; co=old[recipe]
 path=Z('DWL\\Held\\'+race+'\\Held_ON.nif')
 name=Z('DWL_'+race+'HandLantern')
 # Engine Shield equip type (Skyrim.esm EQUP 0x141e8) and armor flag.
 # No LIGH forms, no damage bonus, no existing form or merchant list edits.
 bod=P('II',1<<(39-30),2)
 af=[]
 for k,v in fields(src):
  if k==b'RNAM':af.append((b'ETYP',P('I',0x141e8)))
  af.append((k,{b'EDID':name,b'BOD2':bod,b'FULL':v.rstrip(b'\0')+Z(' (왼손)'),b'MODL':P('I',d)}.get(k,v)))
 newforms[a]=record(src,a,af,U('I',src,8)[0]|(1<<6))
 newforms[d]=replace(ar,d,{b'EDID':Z('DWL_'+race+'HandLanternAA'),b'BOD2':bod,b'MOD2':path,b'MOD3':path})
 newforms[c]=replace(co,c,{b'EDID':Z('DWL_Recipe'+race+'HandLantern'),b'CNAM':P('I',a)})
 assert dict(fields(newforms[d]))[b'MOD2']==path
 assert dict(fields(newforms[a]))[b'MODL']==P('I',d)
 assert dict(fields(newforms[c]))[b'CNAM']==P('I',a)
v,n,nextid=U('fII',dict(fields(header))[b'HEDR'])
assert nextid<=0x830 and len(newforms)==21
chunks=[replace(header,0,{b'HEDR':P('fII',v,n+len(newforms),0x847)})]
for g,rr in groups:
 payload=b''.join(rr+[r for r in newforms.values() if r[:4]==g[8:12]])
 chunks.extend([g[:4]+P('I',len(payload)+24)+g[8:],payload])
final=b''.join(chunks)
assert len(final)>len(b)
print('Experimental held forms: 7 Shield ARMO / 7 ARMA / 7 COBJ preserved all old records; ESP sha256',hashlib.sha256(final).hexdigest())
if not dry:outesp.write_bytes(final)

