#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <cstddef>

// Never load a DLL built against a different executable layout.
#if defined(ENABLE_SKYRIM_AE) && !defined(ENABLE_SKYRIM_SE) && !defined(ENABLE_SKYRIM_VR)
constexpr REL::Version kDwlGame{1,6,1170,0};
constexpr std::size_t kRefDelta=8;
#elif defined(ENABLE_SKYRIM_SE) && !defined(ENABLE_SKYRIM_AE) && !defined(ENABLE_SKYRIM_VR)
constexpr REL::Version kDwlGame{1,5,97,0};
constexpr std::size_t kRefDelta=0;
#else
#error Select exactly one supported DWL runtime
#endif
static_assert(sizeof(RE::ExtraDataList)==0x18+kRefDelta);
static_assert(sizeof(RE::TESObjectREFR)==0x98+kRefDelta);
static_assert(offsetof(RE::Actor,actorState1)==0xC0+kRefDelta);
static_assert(offsetof(RE::Actor,actorState2)==0xC4+kRefDelta);
static_assert(sizeof(RE::Actor)==0x2B0+kRefDelta);
static_assert(sizeof(RE::NiPointLight)==0x150);
#include <Windows.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>

#include <array>
#include <mutex>
#include <optional>
#include <string>
#include <cstdint>
#include <cstring>
#include "State.h"
#include "Language.h"
#include "HudTheme.h"
#include "HudSkins.h"
#include "CustomHud.h"
#include "HudVisibility.h"
#include "LanternCue.h"
#include "LiveArmOverlay.h"
#include "UnifiedRig.h"
#include "CarryRequest.h"
#include "HeldVisibility.h"
#include "MerchantStock.h"
#include "NativeLanternLight.h"

#include "MountPlacement.h"
#include "EmbeddedFlame.h"
#include "HeldLantern.h"
#include "SKSEMenuFramework.h"
#include "TorchGraph.h"
#include "OARBridge.h"

namespace {
using namespace dwl;
constexpr auto plugin="DynamicWearableLantern.esp";
constexpr RE::FormID oilLocal=0x80C, igniteSoundLocal=0x80E, snuffSoundLocal=0x80F;
int lastLanternKind=-1;
TorchGraph torchGraph;
struct GraphAdapter {
 RE::PlayerCharacter* actor;
 bool read(int& v){return actor->GetGraphVariableInt(RE::BSFixedString("iLeftHandType"),v);}
 bool write(int v){return actor->SetGraphVariableInt(RE::BSFixedString("iLeftHandType"),v);}
 bool send(const char* event){return actor->NotifyAnimationGraph(RE::BSFixedString(event));}
};

std::mutex lock,settingsIO;
Session state;
customhud::Skin customSkin;
std::atomic_int sampleMode{0};
NativeLanternLight nativeLight;

std::atomic_bool nativeLightActive{false}, frameworkInput{false}, previewHud{false};

Capture capture;
Binding captureTarget=Binding::Light;
std::atomic_bool keyCollision{false};
std::wstring ini;
std::atomic_bool ready{false}, menuOpen{false}, pending{false}, needsRefresh{false}, sinkReady{false};
std::atomic_uint64_t generation{0};
using Clock=std::chrono::steady_clock;

// Only the SKSE game queue mutates this bounded refresh transaction.
int mountAttemptKind=-1,mountAttemptPosition=-1;
enum class MountAttempt { Fresh, ObserveMoved, ObserveReset };
MountAttempt mountAttempt=MountAttempt::Fresh;
Clock::time_point mountReviewAt{};

std::atomic_bool queued{false}, refillRequested{false}, actionPending{false}, equipmentDirty{false}, gearPending{false};
struct GearGesture {MotionVerb verb;int kind;bool held;Clock::time_point earliest,expires;};
std::optional<GearGesture> gearGesture,retryMotion;
Transfer transfer;
CarryModes modes;
int wornItem=-1,transferItem=-1;
CarryRequest request;
std::atomic_bool preparing{false};
void ClearRequest(){request={};preparing=false;}
constexpr std::uint32_t kModeRecord=0x45444F4D;

Clock::time_point transferStart{};
std::atomic_bool transferPending{false},hudScreenClear{false};
bool deferredToggle=false;
BeltDelay beltDelay;
std::atomic_uint timerPulse{0};
LanternCue action;
OilIntent keyOil;
RE::BSSoundHandle playingSound;
bool equipObserved=false;
HANDLE tickTimer=nullptr;
Clock::time_point settingsDue{};
std::uint64_t configRevision=0;
std::int64_t hudOffDurationMs=0; // snapshot at manual snuff; protected by lock
bool settingsDirty=false,settingsWriteFailed=false;
Clock::time_point lastTick{}, hudUntil{}, hudOffUntil{};  // lastTick is game-thread only; hudUntil protected by lock
bool wasBurning=false, equipped=false, hudPlayable=false, lastFlameLit=false;
int lastFlameKind=-2;
Clock::time_point flameNextCheck{};
struct SaveData { std::uint32_t fuel; std::uint32_t lit; };
static_assert(sizeof(SaveData)==8);
std::optional<SaveData> restore;
constexpr std::uint32_t kSerializationID=0x314C5744u, kFuelRecord=0x4C455546u;

Settings ReadSettings(){
 auto get=[](const wchar_t* k,int d){return static_cast<int>(GetPrivateProfileIntW(L"Runtime",k,GetPrivateProfileIntW(L"DWL",k,d,ini.c_str()),ini.c_str()));};
 return Normalize({get(L"Position",0),get(L"Hotkey",38),get(L"BurnMinutes",30),get(L"AutoRefill",1)!=0,get(L"HudMode",1),get(L"HudSeconds",5),get(L"HudX",1),get(L"HudY",94),get(L"LightRadius",380),get(L"LightBrightness",135),get(L"HudStyle",VanillaHud),get(L"HudScale",100),get(L"HudLabel",1)!=0,get(L"HudPercent",1)!=0,get(L"HudLength",100),get(L"HudHeight",100),get(L"TransferKey",37),get(L"RefillKey",27)});
}
bool WriteSettings(Settings s){
 std::wstring section;
 auto put=[&](const wchar_t* k,int value){section+=k;section+=L'=';section+=std::to_wstring(value);section.push_back(L'\0');};
 put(L"Position",s.position);put(L"Hotkey",s.hotkey);put(L"TransferKey",s.transferKey);put(L"RefillKey",s.refillKey);put(L"BurnMinutes",s.burnMinutes);
 put(L"AutoRefill",s.autoRefill);put(L"HudMode",s.hudMode);put(L"HudSeconds",s.hudSeconds);put(L"HudX",s.hudX);put(L"HudY",s.hudY);put(L"LightRadius",s.lightRadius);put(L"LightBrightness",s.lightBrightness);put(L"HudStyle",s.hudStyle);put(L"HudScale",s.hudScale);put(L"HudLabel",s.hudLabel);put(L"HudPercent",s.hudPercent);put(L"HudLength",s.hudLength);put(L"HudHeight",s.hudHeight);section.push_back(L'\0');
 return WritePrivateProfileSectionW(L"Runtime",section.c_str(),ini.c_str())!=0;
}
void QueueMountPreview();
void ChangeConfig(Settings draft){
 draft=Normalize(draft);
 bool mountChanged;
 {
  std::scoped_lock g(lock);
  if(draft==state.config)return;
  mountChanged=draft.position!=state.config.position;
  if(mountChanged){pending=true;}
  if(draft.hudMode!=state.config.hudMode){hudOffUntil={};hudUntil={};}
  if(draft.autoRefill&&captureTarget==Binding::Refill)capture.Cancel();
  state.Change(draft);
  ++configRevision;settingsDirty=true;settingsDue=Clock::now()+std::chrono::milliseconds(360);
 }
 if(mountChanged)QueueMountPreview();
}
void FlushSettings(bool force=false){
 std::scoped_lock io(settingsIO);
 Settings snapshot;std::uint64_t revision;
 {
  std::scoped_lock g(lock);
  if(!settingsDirty||(!force&&Clock::now()<settingsDue))return;
  snapshot=state.config;revision=configRevision;
 }
 const bool saved=WriteSettings(snapshot);
 std::scoped_lock g(lock);
 if(revision!=configRevision)return;
 settingsWriteFailed=!saved;
 if(saved)settingsDirty=false;
 else settingsDue=Clock::now()+std::chrono::seconds(3);
}
std::string KeyLabel(int scan){
 const LONG packed=static_cast<LONG>(((scan&0x7f)<<16)|((scan&0x80)?0x01000000:0));
 wchar_t key[80]{};
 char utf8[320]{};
 if(GetKeyNameTextW(packed,key,80)>0&&WideCharToMultiByte(CP_UTF8,0,key,-1,utf8,320,nullptr,nullptr)>0)return utf8;
 return "DX "+std::to_string(scan);
}
template<class T>T* Form(RE::FormID id){
 auto* data=RE::TESDataHandler::GetSingleton();
 return data?data->LookupForm<T>(id,plugin):nullptr;
}
int ReadItem(RE::PlayerCharacter* player){
 if(!player)return -1;
 // Resolve all variants with a single inventory walk, even when the model is rebuilding.
 std::array<RE::TESObjectARMO*,2*kLanternKinds> forms{};
 for(int k=0;k<2*kLanternKinds;++k)forms[k]=Form<RE::TESObjectARMO>(PresentationArmor(k));
 const auto inv=player->GetInventory([&](RE::TESBoundObject& obj){
  return obj.IsArmor()&&std::find(forms.begin(),forms.end(),&obj)!=forms.end();
 });
 for(int i=0;i<2*kLanternKinds;++i){
  const int k=(i+kLanternKinds)%(2*kLanternKinds); // Prefer held when both slots are occupied.
  auto it=inv.find(forms[k]);
  if(it!=inv.end()&&it->second.first>0&&it->second.second&&it->second.second->IsWorn())return k;
 }
 return -1;
}
int WornLantern(RE::PlayerCharacter* p){
 wornItem=ReadItem(p);
 return modes.show(wornItem);
}
RE::TESObjectARMO* WornForm(){
 return ValidPresentation(wornItem)?Form<RE::TESObjectARMO>(PresentationArmor(wornItem)):nullptr;
}
RE::TESObjectARMA* WornAddon(int k){
 return ValidPresentation(k)?Form<RE::TESObjectARMA>(PresentationAddon(HeldFamily(k))):nullptr;
}
RE::NiAVObject* WornClone(RE::PlayerCharacter* p,int k){
 auto* armor=WornForm();
 auto* addon=WornAddon(k);
 if(!p||!armor||!addon)return nullptr;
 if(auto* equippedClone=FindHeldClone(p,armor,addon))return equippedClone;
 // Some biped rebuilds publish only the item or the addon first.
 if(const auto& biped=p->GetBiped(false);biped)
  for(const auto& part:biped->objects)
   if((part.item==armor||part.addon==addon)&&DualRig(part.partClone.get()))return part.partClone.get();
 return nullptr;
}
bool Paused(){auto* ui=RE::UI::GetSingleton();return !ui||ui->GameIsPaused()||ui->IsMenuOpen("Console")||ui->IsMenuOpen("Main Menu")||ui->IsMenuOpen("Loading Menu")||ui->IsMenuOpen("Dialogue Menu")||ui->IsMenuOpen("DialogueMenu");}
bool SafeModelRefresh(RE::PlayerCharacter* p){return p&&p->Get3D(false)&&!p->IsDead()&&!p->IsOnMount()&&!p->IsInCombat()&&!p->IsSwimming()&&!Paused();}
bool Playable(RE::PlayerCharacter* p){
 return p&&p->Get3D(false)&&!p->IsDead()&&!Paused()&&!menuOpen.load();
}
// Prime every add-on before the player can equip them. ON/OFF input no
// longer invalidates cached equipment 3D or needs any armor re-equip.
void PrimeModels(int position){
 for(int k=0;k<kLanternKinds;++k)if(auto* aa=Form<RE::TESObjectARMA>(lanternFamilies[k].addon)){
  for(auto& model:aa->bipedModels)model.SetModel(EmbeddedModelPath(k,position));
 }
}
// Only called on SKSE's game task queue. Do not hold engine pointers across tasks.
void Apply(bool force=false){
 if(!ready.load())return;
 auto* p=RE::PlayerCharacter::GetSingleton();
 const int worn=WornLantern(p);
 // An unpaused SMF overlay does not block model refresh. Real pause,
 // unload and active arm motion do; leave the latest selection pending.
 if(Paused()){pending=true;return;}
 if(transfer.active()||livearm::Active()||action.active()||(worn>=0&&!SafeModelRefresh(p))){pending=true;return;}
 Session snapshot;{std::scoped_lock g(lock);snapshot=state;pending=false;}
 bool changed=false, anyForm=false;
 for(int kind=0;kind<kLanternKinds;++kind){
  auto* aa=Form<RE::TESObjectARMA>(lanternFamilies[kind].addon);if(!aa)continue;
  anyForm=true;
  const auto path=EmbeddedModelPath(kind,snapshot.config.position);
  for(auto& model:aa->bipedModels){
   const auto* old=model.GetModel();
   if(!old||std::strcmp(old,path)!=0){model.SetModel(path);if(kind==worn)changed=true;}
  }
 }
 if(!anyForm){needsRefresh=false;return;}
 const int pos=snapshot.config.position;
 if(worn<0||IsHeldKind(worn)){needsRefresh=false;mountAttemptKind=-1;return;}
 if(changed||force||mountAttemptKind!=worn||mountAttemptPosition!=pos){
  mountAttemptKind=worn;mountAttemptPosition=pos;mountAttempt=MountAttempt::Fresh;
 }
 auto* armor=WornForm();
 auto* addon=Form<RE::TESObjectARMA>(lanternFamilies[worn].addon);
 const auto now=Clock::now();
 // Check the actual equipped bones. A successful ARMA SetModel says
 // nothing about the existing BipedAnim clone surviving a path change.
 if(mountAttempt==MountAttempt::ObserveMoved&&now<mountReviewAt){needsRefresh=true;return;}
 if(ApplyLiveMount(p,armor,addon,worn,pos,false)){
  needsRefresh=false;flameNextCheck={};return;
 }
 if(mountAttempt==MountAttempt::Fresh&&ApplyLiveMount(p,armor,addon,worn,pos,true)){
  mountAttempt=MountAttempt::ObserveMoved;mountReviewAt=now+std::chrono::milliseconds(90);
  needsRefresh=true;flameNextCheck={};return;
 }
 // Carry changes already have both rigs. Never reset the player to switch.
 if(!changed&&!force&&mountAttempt!=MountAttempt::ObserveReset){needsRefresh=false;return;}
 if(mountAttempt!=MountAttempt::ObserveReset){
  // One fallback for legacy/incomplete clones. Do not churn mannequin,
  // armor inventory or unrelated equip slots, and never loop player resets.
  mountAttempt=MountAttempt::ObserveReset;mountReviewAt=now+std::chrono::milliseconds(950);
  nativeLight.Clear();nativeLightActive=false;
  p->DoReset3D(false);flameNextCheck={};
 }
 if(now<mountReviewAt){needsRefresh=true;}
 else{needsRefresh=false;}

}
// Inventory, equipment and model operations stay on Skyrim's game thread.
bool CheckOil(RE::PlayerCharacter* p,bool consume){
 auto* h=RE::TESDataHandler::GetSingleton();
 auto* oil=h?h->LookupForm<RE::TESObjectMISC>(oilLocal,plugin):nullptr;
 if(!oil)return false;
 auto count=[&]{
  const auto items=p->GetInventoryCounts([&](RE::TESBoundObject& item){return &item==oil;});
  const auto it=items.find(oil);return it==items.end()?0:it->second;
 };
 const auto before=count();
 if(before<=0)return false;
 if(!consume)return true;
 p->RemoveItem(oil,1,RE::ITEM_REMOVE_REASON::kRemove,nullptr,nullptr);
 return count()<before;
}
void RevealHud(Clock::time_point now){hudOffUntil={};hudUntil=now+std::chrono::milliseconds(HudDisplayDurationMs(state.config));} // lock held
std::int64_t Millis(Clock::time_point now){
 return std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
}
// Locomotion deliberately does NOT gate the overlay: the opposite arm and
// the lower body remain entirely under the active behavior (idle/walk/run).
ArmAccess ArmAccessFor(RE::PlayerCharacter* actor){
 if(!Playable(actor)||actor->IsOnMount()||actor->IsSwimming())return {};
 auto* camera=RE::PlayerCamera::GetSingleton();
 if(!camera||camera->IsInFirstPerson())return {};
 const auto state=actor->GetWeaponState();
 const auto& flags=actor->actorState2;
 const bool busy=actor->GetAttackState()!=RE::ATTACK_STATE_ENUM::kNone||
                 flags.wantBlocking||flags.staggered||flags.recoil;
 return ArmWindow(state,true,busy,actor->IsInCombat());
}
// Tick has already checked playable state, the player model and menus.
carry::HeldView HeldViewFor(RE::PlayerCharacter* actor){
 if(actor->IsOnMount()||actor->IsSwimming())return {};
 auto* camera=RE::PlayerCamera::GetSingleton();
 if(!camera||camera->IsInFirstPerson())return {};
 if(!actor->IsWeaponDrawn())return {true,false,false};
 auto* right=actor->GetEquippedObject(false);
 const auto* w=right?right->As<RE::TESObjectWEAP>():nullptr;
 const bool twoHanded=w&&(w->IsTwoHandedSword()||w->IsTwoHandedAxe()||w->IsBow()||w->IsCrossbow());
 return {true,true,twoHanded};
}
bool StartArmMotion(RE::PlayerCharacter* actor,int position,MotionVerb verb,bool held=false){
 const bool carries=held||IsHeldKind(WornLantern(actor));
 const bool lightCue=verb==MotionVerb::Ignite||verb==MotionVerb::Snuff;
 const auto access=ArmAccessFor(actor);
 const int pose=lightCue?access.LightPose(carries,position):(carries?kHeldArmPosition:position);
 return (lightCue?access.Cue(pose):access.Allows(pose))&&livearm::Begin(actor->Get3D(false),pose,verb,Clock::now());
}
void DropGearGesture(){gearGesture.reset();gearPending=false;}
// No inventory conversion, equip events, model swaps or player resets.
void FinishTransfer(){
 if(transfer.active())livearm::Cancel();
 transfer={};transferPending=false;transferItem=-1;
}
Hands Conflicts(RE::PlayerCharacter* p){
 using Slot=RE::BGSBipedObjectForm::BipedObjectSlot;
 Hands h{};
 auto* left=p->GetEquippedObject(true);
 if(!left)left=p->GetActorRuntimeData().selectedSpells[0];
 auto* right=p->GetEquippedObject(false);
 auto* both=right?right->As<RE::TESObjectWEAP>():nullptr;
 if(both&&(both->IsTwoHandedAxe()||both->IsTwoHandedSword()||both->IsBow()||both->IsCrossbow()))
  h.both=both->GetFormID();
 if(auto* shield=p->GetWornArmor(Slot::kShield);shield&&shield!=WornForm())h.shield=shield->GetFormID();
 if(left&&left!=WornForm()&&left->GetFormID()!=h.both&&left->GetFormID()!=h.shield){
  if(left->As<RE::SpellItem>())h.spell=left->GetFormID();
  else if(auto* weapon=left->As<RE::TESObjectWEAP>();weapon&&weapon->IsHandToHandMelee()){} // Empty fist.
  else if(left->As<RE::TESObjectWEAP>()||left->As<RE::TESObjectLIGH>()||left->As<RE::TESObjectARMO>())h.left=left->GetFormID();
 }
 return h;
}
// Use Skyrim's actual torch graph and let OAR resolve the active clip.
// No torch inventory item, extra light, animation file copy or global override.
bool SyncTorch(RE::PlayerCharacter* p,int kind,bool third,std::int64_t now){
 const bool inHand=IsHeldKind(kind);
 oar::flags.store((inHand?oar::InHand:0u)|(transfer.active()?oar::Moving:0u),std::memory_order_release);
 const auto motion=livearm::current.load();
 const bool passing=motion&&IsTransfer(motion->verb)&&motion->assist[0];
 const bool want=inHand&&third&&oar::ready.load()&&transfer.torchWindow(now,passing);
 if(!want&&!torchGraph.owned){oar::native=false;return false;}
 auto* root=p->Get3D(false);
 if(!root)return false;
 auto* right=p->GetEquippedObject(false);
 auto stance=TorchStance::Lowered;
 if(p->IsWeaponDrawn()){
  auto* weapon=right?right->As<RE::TESObjectWEAP>():nullptr;
  const bool magic=(right&&right->As<RE::SpellItem>())||(weapon&&weapon->IsStaff());
  stance=magic?TorchStance::Magic:TorchStance::Weapon;
 }
 GraphAdapter graph{p};
 const bool other=bool(Conflicts(p).first());
 const bool active=torchGraph.update(graph,want,other,stance,reinterpret_cast<std::uintptr_t>(root),now);
 oar::native=active;
 return active;
}
bool ReleaseConflict(RE::PlayerCharacter* p,Obstruction conflict){
 if(!conflict||Conflicts(p).first()!=conflict)return false;
 if(conflict.type==Conflict::Spell){
  auto* spell=RE::TESForm::LookupByID<RE::SpellItem>(conflict.id);
  auto* vm=RE::BSScript::Internal::VirtualMachine::GetSingleton();
  auto* policy=vm?vm->GetObjectHandlePolicy():nullptr;
  if(!spell||!policy)return false;
  auto id=policy->GetHandleForObject(p->GetFormType(),p);
  if(id==policy->EmptyHandle())return false;
  RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> result;
  return vm->DispatchMethodCall(id,"Actor","UnequipSpell",
   RE::MakeFunctionArguments(static_cast<RE::SpellItem*>(spell),std::int32_t{0}),result);
 }
 auto* manager=RE::ActorEquipManager::GetSingleton();
 auto* form=RE::TESForm::LookupByID(conflict.id);
 auto* object=form?form->As<RE::TESBoundObject>():nullptr;
 if(!manager||!object||object==WornForm())return false;
 // The explicit LeftHand equip slot matters for two copies of the same sword.
 const auto* slot=conflict.type==Conflict::Left?RE::TESForm::LookupByID<RE::BGSEquipSlot>(0x13F43):nullptr;
 if(conflict.type==Conflict::Left&&!slot)return false;
 manager->UnequipObject(p,object,nullptr,1,slot,false,false,false,true);
 return true; // Success is determined from the next live equipment snapshot.
}
RE::NiPoint3 BeltSocket(RE::NiAVObject* root){
 static const RE::BSFixedString bone("NPC Pelvis [Pelv]");
 auto* pelvis=root->GetObjectByName(bone);
 auto local=MountPose(transfer.position).translate;
 auto socket=pelvis?pelvis->world*local:root->world*RE::NiPoint3{local.x,local.y,68.91f+local.z};
 socket.z+=3.4f*std::abs(root->world.scale);
 return socket;
}
bool TransferPose(RE::PlayerCharacter* p){
 auto* root=p->Get3D(false);
 return root&&livearm::BeginTransfer(root,transfer,transferStart,BeltSocket(root),p->GetWeaponState()==RE::WEAPON_STATE::kSheathed);
}
void RequestTransfer(RE::PlayerCharacter* actor){
 if(request.active()||transfer.active()||!Playable(actor))return;
 const int kind=WornLantern(actor);
 if(kind<0||SwitchFor(actor,kind)==SwitchMode::Blocked)return;
 request.queue(wornItem,kind,IsHeldKind(kind)?Hands{}:Conflicts(actor),Millis(Clock::now()));
 preparing=true;
}
void PrepareTransfer(RE::PlayerCharacter* p,int kind,Clock::time_point now){
 if(!request.active())return;
 if(SwitchFor(p,kind)==SwitchMode::Blocked){ClearRequest();return;}
 const auto conflicts=IsHeldKind(kind)?Hands{}:Conflicts(p);
 const bool occupied=action.active()||deferredToggle||(gearGesture.has_value()&&ArmAccessFor(p).visible)||livearm::Active();
 const auto decision=request.step(wornItem,kind,conflicts,Millis(now),occupied,DualRig(WornClone(p,kind)));
 if(decision==Preparation::Cancel){ClearRequest();return;}
 if(decision==Preparation::Release){
  if(!ReleaseConflict(p,conflicts.first()))ClearRequest();
  return;
 }
 if(decision!=Preparation::Begin)return;
 int pos;{std::scoped_lock g(lock);pos=state.config.position;}
 transferStart=now;transferItem=wornItem;
 transfer={kind,pos,Millis(now),false};
 if(ArmAccessFor(p).visible){
  // Wait for the post-unequip skeleton. Never jump over the contact phase.
  if(!TransferPose(p)){transfer={};transferItem=-1;return;}
 }else transfer.start-=transfer.contactMs(); // First person has no third-person pose.
 ClearRequest();retryMotion.reset();transferPending=true;
}
int AdvanceTransfer(RE::PlayerCharacter* actor,int kind,Clock::time_point now){
 const auto ms=Millis(now);
 if(transfer.active()){
  if(transferItem!=wornItem||kind!=transfer.expected()||SwitchFor(actor,kind)==SwitchMode::Blocked){
   FinishTransfer();return kind;
  }
  if(!transfer.changed&&ArmAccessFor(actor).visible&&!livearm::Active()){
   // A biped rebuild can invalidate the nodes between release and contact.
   // Reacquire the new skeleton before committing a third-person transfer.
   if(transfer.done(ms)){FinishTransfer();return kind;}
   if(!TransferPose(actor))return kind;
  }
  if(transfer.due(ms)){
   if(transfer.taking()&&Conflicts(actor).first()){FinishTransfer();return kind;}
   if(modes.commit(wornItem,transfer,ms)){
    kind=modes.show(wornItem);
    nativeLight.Clear();nativeLightActive=false;
    lastFlameKind=-2;flameNextCheck={};
   }
  }
  if(transfer.done(ms))FinishTransfer();
 }
 // A later, deliberate equipment change wins. Never keep unequipping it.
 if(IsHeldKind(kind)&&!transfer.active()&&Conflicts(actor).first()){
  modes.flips^=1u<<wornItem;kind=modes.show(wornItem);
 }
 return kind;
}

class EquipListener final:public RE::BSTEventSink<RE::TESEquipEvent>{
 public:
 RE::BSEventNotifyControl ProcessEvent(const RE::TESEquipEvent* e,RE::BSTEventSource<RE::TESEquipEvent>*) override{
  if(!e||!ready.load()||e->actor.get()!=RE::PlayerCharacter::GetSingleton())return RE::BSEventNotifyControl::kContinue;
  for(int id=0;id<2*kLanternKinds;++id){
   if(auto* armor=Form<RE::TESObjectARMO>(PresentationArmor(id));armor&&armor->GetFormID()==e->baseObject){
    equipmentDirty.store(true);break;
   }
  }
  return RE::BSEventNotifyControl::kContinue;
 }
};
EquipListener equipListener;
void StopAction(bool interrupt){
 actionPending=false;action.cancel();
 if(interrupt){
  livearm::Cancel();deferredToggle=false;beltDelay={};
  if(playingSound.IsValid())playingSound.FadeOutAndRelease(45);
 }
 playingSound=RE::BSSoundHandle{};
}
void PlayActionSound(RE::PlayerCharacter* actor,ActionCue cue){
 auto* data=RE::TESDataHandler::GetSingleton();
 auto* audio=RE::BSAudioManager::GetSingleton();
 if(!data||!audio)return;
 auto* snd=data->LookupForm<RE::BGSSoundDescriptorForm>(
  cue==ActionCue::Ignite?igniteSoundLocal:snuffSoundLocal,plugin);
 if(!snd||!audio->BuildSoundDataFromDescriptor(playingSound,snd))return;
 playingSound.SetPosition(actor->GetPosition());
 if(auto* root=actor->Get3D(false))playingSound.SetObjectToFollow(root);
 playingSound.Play();
}
Clock::time_point lastEmptyNotification{};
void NotifyEmptyFuel(){
 
 const auto now=Clock::now();
 if(lastEmptyNotification!=Clock::time_point{}&&now-lastEmptyNotification<std::chrono::milliseconds(700))return;
 lastEmptyNotification=now;
 // UTF-8 escaped independently of MSVC's source and execution code page.
 RE::DebugNotification(Localize("Not enough lantern oil.","\352\270\260\353\246\204\354\235\264 \353\266\200\354\241\261\355\225\251\353\213\210\353\213\244."));
}
void RequestAction(RE::PlayerCharacter* actor,int kind,SwitchMode mode){
 if(mode==SwitchMode::Blocked||action.active())return;
 if(transfer.active()){deferredToggle=true;return;}
 const bool combat=mode==SwitchMode::Combat;
 if(combat){beltDelay={};deferredToggle=false;}
 if(kind!=lastLanternKind){deferredToggle=true;return;}
 if(gearGesture&&!ArmAccessFor(actor).visible)DropGearGesture();
 if(gearGesture||(!combat&&livearm::Active())){deferredToggle=true;return;}
 if(auto g=livearm::current.load();g&&!livearm::LightGesture(g->verb)){deferredToggle=true;return;}
 
 bool lit,empty,autoRefill;int position;
 {std::scoped_lock g(lock);lit=state.lit;empty=!state.fuel;autoRefill=state.config.autoRefill;position=state.config.position;}
 if(!lit&&empty&&!autoRefill){
  int code;{std::scoped_lock g(lock);code=state.config.refillKey;}
  auto help=std::string(Localize("Refill the lantern with ","랜턴 기름 보충 키  "))+KeyLabel(code);
  RE::DebugNotification(help.c_str());return;
 }
 if(!lit&&empty&&!CheckOil(actor,false)){NotifyEmptyFuel();return;}
 const auto cue=lit?ActionCue::Snuff:ActionCue::Ignite;
 action.begin(cue,Millis(Clock::now()),mode);actionPending=true;
 const auto verb=lit?MotionVerb::Snuff:MotionVerb::Ignite;
 retryMotion.reset();
 if(combat&&livearm::Active())livearm::Cancel();
 const bool started=StartArmMotion(actor,position,verb);
 // A combat press still changes the light immediately. Only the gesture
 // waits for a safe animation window, never a second fuel or sound cue.
 action.waitForMarker=!combat&&started;
 if(!started){
  auto* camera=RE::PlayerCamera::GetSingleton();
  if(camera&&!camera->IsInFirstPerson()){
   const auto now=Clock::now();
   retryMotion=GearGesture{verb,kind,IsHeldKind(kind),now,now+std::chrono::milliseconds(2600)};
  }
 }
 action.marker=action.waitForMarker; // Native gesture uses the same steady clock as the sound/light cue.
 if(!action.waitForMarker){
  action.markAudio(Millis(Clock::now()));PlayActionSound(actor,cue);
 }
}
bool Refill(RE::PlayerCharacter* p, bool relight){
 if(!CheckOil(p,true)){return false;}
 {std::scoped_lock g(lock);state.Refill();if(relight)state.lit=true;RevealHud(Clock::now());}
 
 return true;
}
void RequestOil(RE::PlayerCharacter* p,int kind,SwitchMode mode,bool fromKey){
 if(mode==SwitchMode::Blocked||kind!=lastLanternKind||action.active()||livearm::Active()||
    (gearGesture&&ArmAccessFor(p).visible)||request.active()||transfer.active()||deferredToggle)return;
 Session snapshot;{std::scoped_lock g(lock);snapshot=state;}
 const auto check=ManualOil(snapshot,fromKey);
 if(check==OilCheck::Disabled)return;
 if(check==OilCheck::Full){
  RE::DebugNotification(Localize("Lantern oil is full.","랜턴 기름이 가득 찼습니다."));return;
 }
 if(!CheckOil(p,false)){NotifyEmptyFuel();return;}
 retryMotion.reset();
 const auto now=Clock::now();
 // First person has no third-person arm pass. Both views use one oil cue.
 const auto access=ArmAccessFor(p);
 if(access.visible&&!StartArmMotion(p,snapshot.config.position,MotionVerb::Ignite,IsHeldKind(kind)))return;
 action.begin(ActionCue::Refill,Millis(now),mode);
 action.keepLit=snapshot.lit;
 actionPending=true;
}
bool AdvanceAction(RE::PlayerCharacter* actor,SwitchMode mode,Clock::time_point now){
 if(!action.active())return false;
 if(mode==SwitchMode::Blocked){StopAction(true);return false;}
 // Combat can start during a reach. Advance the cue independently of the gesture.
 action.updateMode(mode);
 const auto ms=Millis(now);
 if(action.audioDue(ms)){
  action.markAudio(ms);PlayActionSound(actor,action.action);
 }
 if(!action.ready(ms))return false;
 const auto cue=action.action;
 const bool keepLit=action.keepLit;
 // The scene overlay expires independently. Never rebuild player 3D at the light cue.
 StopAction(false);
 if(cue==ActionCue::Refill){
  {std::scoped_lock g(lock);if(ManualOil(state,false)!=OilCheck::Ready)return false;}
  if(!Refill(actor,keepLit)){NotifyEmptyFuel();return false;}
  return true;
 }
 if(cue==ActionCue::Ignite){
  bool empty,autoRefill;
  {std::scoped_lock g(lock);empty=!state.fuel;autoRefill=state.config.autoRefill;}
  if(empty&&(!autoRefill||!Refill(actor,false))){NotifyEmptyFuel();return false;}
 }
 {
  std::scoped_lock g(lock);
  const bool on=cue==ActionCue::Ignite;
  if(state.lit==on)return false;
  state.lit=on;
  if(cue==ActionCue::Snuff&&(state.config.hudMode==WhileLit||state.config.hudMode==EventOnly)){
   hudUntil={};
   hudOffDurationMs=HudDisplayDurationMs(state.config);
   hudOffUntil=now+std::chrono::milliseconds(hudOffDurationMs);
  }else RevealHud(now);
 }
 lastTick=now;wasBurning=false;
 return true;
}
void SyncLight(RE::PlayerCharacter* actor,int kind){
 Session snapshot;{std::scoped_lock g(lock);snapshot=state;}
 auto* clone=IsHeldKind(kind)?WornClone(actor,kind):nullptr;

 nativeLightActive=nativeLight.Sync(actor,snapshot.lit&&kind>=0,snapshot.config.position,kind,
    ComputeLightSettings(snapshot.config,snapshot.fuel),clone);
}
void UpdateEmbeddedFlame(RE::PlayerCharacter* actor,int kind,bool lit,Clock::time_point now){
 if(!ValidPresentation(kind)||!actor)return;
 auto* clone=WornClone(actor,kind);
 if(!DualRig(clone))return;
 const bool hand=IsHeldKind(kind);
 ShowRig(clone,hand,lit);
 lastFlameKind=kind;lastFlameLit=lit;flameNextCheck=now;
}

void PreviewMount(RE::PlayerCharacter* p,Clock::time_point now){
 if(!SafeModelRefresh(p)||livearm::Active()||action.active()){
  
  return;
 }
 if(pending.load()||needsRefresh.load())Apply();
 if(!SafeModelRefresh(p))return;
 const int kind=WornLantern(p);
 bool lit;{std::scoped_lock g(lock);lit=kind>=0&&state.lit;}
 UpdateEmbeddedFlame(p,kind,lit,now);
 SyncLight(p,kind);
}

// The ImGui render callback must not traverse Skyrim's menu data.
// hudScreenClear is also read on the game queue during transfers.
struct HudMenuEvents final : RE::BSTEventSink<RE::MenuOpenCloseEvent>{
 RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* e,RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override{
  if(e&&(e->opening||e->menuName=="HUD Menu"))hudScreenClear=false;
  return RE::BSEventNotifyControl::kContinue;
 }
} hudMenuEvents;
void RefreshHudScreen(){
 auto* ui=RE::UI::GetSingleton();
 if(!ui){hudScreenClear=false;return;}
 RE::BSSpinLockGuard guard(ui->processMessagesLock);
 HudVisibility screen;
 using F=RE::UI_MENU_FLAGS;
 for(const auto& [name,entry]:ui->menuMap){
  auto* m=entry.menu.get();
  if(!m||!m->OnStack())continue;
  screen.observe(name.c_str(),m->menuFlags.any(F::kPausesGame,F::kUsesCursor,F::kUsesMenuContext,
      F::kModal,F::kFreezeFrameBackground,F::kInventoryItemMenu,F::kApplicationMenu));
  if(screen.blocked)break;
 }
 hudScreenClear=screen.visible(ui->IsShowingMenus(),ui->closingAllMenus,ui->GameIsPaused(),menuOpen.load()&&previewHud.load());
}
void Tick(){
 RefreshHudScreen();
 FlushSettings();
 auto* p=RE::PlayerCharacter::GetSingleton();
 const auto now=Clock::now();
 const bool playable=Playable(p);
 const int kind=playable?AdvanceTransfer(p,WornLantern(p),now):-1;
 const bool worn=kind>=0;
 if(!playable||!p->Get3D(false)){
  keyOil={};
  if(p&&p->Get3D(false)&&p->IsDead())SyncTorch(p,-1,false,Millis(now));
  if(!p||!p->Get3D(false)){oar::flags=0;oar::native=false;}
  else oar::flags.fetch_and(~unsigned(oar::Moving));
  ClearRequest();
  FinishTransfer();retryMotion.reset();
  if(action.active())StopAction(true);
  livearm::Cancel();livearm::SetHold(nullptr,false);deferredToggle=false;beltDelay={};
  auto* ui=RE::UI::GetSingleton();
  if(!p||!p->Get3D(false)||p->IsDead()||!ui||ui->IsMenuOpen("Main Menu")||ui->IsMenuOpen("Loading Menu")){
   nativeLight.Clear();nativeLightActive=false;

  }else if(menuOpen.load()&&SafeModelRefresh(p)){
   // Also retry if the engine was briefly blocked or the worn 3D is rebuilding.
   PreviewMount(p,now);
  }else if(menuOpen.load()){
   
   Session snapshot;{std::scoped_lock g(lock);snapshot=state;}
   if(nativeLight.IsRegistered())nativeLight.UpdateTuning(ComputeLightSettings(snapshot.config,snapshot.fuel));
  }
  std::scoped_lock g(lock);hudPlayable=false;lastTick=now;wasBurning=false;
  return;
 }
 const auto mode=SwitchFor(p,kind);
 const bool canChange=mode!=SwitchMode::Blocked;
 const int previous=lastLanternKind;
 const bool modelChanged=kind!=previous;
 const bool switched=kind>=0&&previous>=0&&modelChanged;
 const bool sameLanternTransfer=switched&&HeldFamily(kind)==HeldFamily(previous);
 const bool dirty=equipmentDirty.exchange(false);
 const auto gearVerb=EquipmentGesture(previous,kind,equipObserved,dirty);
 equipObserved=true;
 if(modelChanged){
  mountAttemptKind=-1;
  const bool pendingToggle=kind>=0&&deferredToggle&&beltDelay.until==Clock::time_point{};
  beltDelay={};
  if(action.active())StopAction(true);
  if(!transfer.active())livearm::Cancel();
  if(request.active()&&request.item!=wornItem)ClearRequest();
  retryMotion.reset();
  deferredToggle=pendingToggle;
  DropGearGesture();
 }
 // Equip events can arrive while inventory is open, or an item can be
 // removed and re-equipped between ticks. Do not discard the last event.
 if(!sameLanternTransfer&&!transfer.active()&&(gearVerb||(dirty&&worn))){
  const auto verb=gearVerb.value_or(MotionVerb::Equip);
  const auto settle=std::chrono::milliseconds(verb==MotionVerb::Equip?160:90);
  gearGesture=GearGesture{verb,kind,IsHeldKind(kind)||(verb==MotionVerb::Unequip&&IsHeldKind(previous)),now+settle,now+std::chrono::milliseconds(4800)};
  gearPending=true;
 }
 auto dt=std::chrono::duration_cast<std::chrono::milliseconds>(now-lastTick).count();
 if(lastTick==Clock::time_point{}||dt<0||dt>1500)dt=0;
 lastTick=now;
 bool empty=false, autoRefill=false;
 {
  std::scoped_lock g(lock);
  hudPlayable=true;
  if(modelChanged||!worn)hudOffUntil={};
  if(worn&&(!equipped||switched))RevealHud(now);
  if(((switched&&!sameLanternTransfer)||(!worn&&equipped))&&state.lit){state.lit=false;}
  equipped=worn;
  if(canChange&&wasBurning){
   const auto before=state.fuel;
   empty=state.Burn(static_cast<std::uint32_t>(dt));
   if(state.config.hudMode==EventOnly&&CrossedLowFuel(before,state.fuel,Capacity(state.config)))RevealHud(now);
  }
  autoRefill=state.config.autoRefill;
 }
 if(canChange&&empty&&autoRefill&&action.action!=ActionCue::Refill){
  if(Refill(p,true))empty=false;
 }
 if(!canChange){refillRequested=false;keyOil={};}
 if(empty){
  {std::scoped_lock g(lock);RevealHud(now);}
  
 }
 {std::scoped_lock g(lock);wasBurning=canChange&&state.lit;}
 if(empty&&action.action==ActionCue::Snuff)StopAction(true);
 const auto access=ArmAccessFor(p);
 const bool vanillaCarry=SyncTorch(p,kind,access.visible,Millis(now));
 // Avoid blending through the legacy resting stance during a handoff.
 const bool leaveArmToGame=vanillaCarry||(oar::ready.load()&&transfer.active()&&livearm::Active());
 if(!canChange&&beltDelay.until!=Clock::time_point{}){deferredToggle=false;beltDelay={};}
 // If a weapon transition interrupts the approach, replay the visual
 // only. Capturing the old gesture never extends its skeleton lifetime.
 const auto prior=livearm::current.load();
 livearm::Maintain(p->Get3D(false),access,now);
 if(transfer.active()&&livearm::Active()){
  if(auto* root=p->Get3D(false))livearm::RefreshSocket(root,BeltSocket(root),p->GetWeaponState()==RE::WEAPON_STATE::kSheathed);
 }
 if(prior&&!livearm::Active()&&access.visible&&!modelChanged&&
    now-prior->start<std::chrono::milliseconds(MotionMs(prior->verb))){
  // Keep elapsed phase on a skeleton change instead of replaying sounds or input.
  if(IsTransfer(prior->verb)&&transfer.active())TransferPose(p);
  else if(!IsTransfer(prior->verb))
   livearm::Begin(p->Get3D(false),prior->position,prior->verb,prior->start);
 }
 if(prior&&!livearm::Active()&&!modelChanged&&
    (prior->verb==MotionVerb::Ignite||prior->verb==MotionVerb::Snuff)&&
    now-prior->start<std::chrono::milliseconds(410)){
  retryMotion=GearGesture{prior->verb,kind,IsHeldKind(kind),now,now+std::chrono::milliseconds(2600)};
 }
 if(retryMotion){
  auto* camera=RE::PlayerCamera::GetSingleton();
  if(retryMotion->kind!=kind||!canChange||now>=retryMotion->expires||!camera||camera->IsInFirstPerson()||
     (empty&&retryMotion->verb==MotionVerb::Ignite))retryMotion.reset();
  else if(!transfer.active()&&!livearm::Active()&&access.visible){
   int pos;{std::scoped_lock guard(lock);pos=state.config.position;}
   if(StartArmMotion(p,pos,retryMotion->verb))retryMotion.reset();
  }
 }

 const auto heldView=IsHeldKind(kind)?HeldViewFor(p):carry::HeldView{};

 RE::NiNode* heldParent=nullptr;
 RE::NiNode* heldGrip=nullptr;

 RE::NiAVObject* heldClone=nullptr;
 std::optional<RE::NiPoint3> heldFlame;
 if(IsHeldKind(kind)){
  heldClone=WornClone(p,kind);
  if(heldClone){
   const auto mount=FindFlameMount(heldClone,kind);
   if(IsVerifiedLeftMount(mount.bone)){
    heldFlame=mount.bone->world*mount.center;
    auto* n=mount.bone;
    for(unsigned depth=0;n&&depth<24;++depth,n=n->parent){
     const char* name=n->name.c_str();
     if(name&&IsHeldGripName(name))heldGrip=n;
     if(name&&(std::string_view(name)==carry::hand||std::string_view(name)=="SHIELD")){heldParent=n;break;}
    }
   }
  }
 }
 if(!heldParent||!heldGrip||heldGrip->parent!=heldParent)heldGrip=nullptr;
 if(heldGrip)carry::Restore(p,heldClone,heldGrip,heldView);
 livearm::SetHold(p->Get3D(false),IsHeldKind(kind)&&access.held,heldParent,heldFlame?&*heldFlame:nullptr,leaveArmToGame,heldGrip);
 livearm::Pulse(p->Get3D(false));
 AdvanceAction(p,mode,now);
 lastLanternKind=kind;
 if(modelChanged||pending.load()||needsRefresh.load())Apply();
 bool visualLit;{std::scoped_lock g(lock);visualLit=worn&&state.lit;}
 UpdateEmbeddedFlame(p,kind,visualLit,now);

SyncLight(p,kind);

 if(gearGesture){
  const auto cue=*gearGesture;
  if(now>=cue.expires||cue.kind!=kind)DropGearGesture();
  else if(now>=cue.earliest&&!livearm::Active()&&access.visible){
   int position;{std::scoped_lock g(lock);position=state.config.position;}
   if(StartArmMotion(p,position,cue.verb,cue.held))DropGearGesture();
  }
 }
 PrepareTransfer(p,kind,now);
 // Never overlap an oil reach with an equip, transfer or light cue.
 const bool oilFree=canChange&&!action.active()&&!transfer.active()&&!request.active()&&
    (!gearGesture||!access.visible)&&!livearm::Active()&&!deferredToggle;
 const bool keyReady=keyOil.take(wornItem,Millis(now),oilFree);
 const bool menuReady=oilFree&&refillRequested.exchange(false);
 if(keyReady||menuReady)RequestOil(p,kind,mode,!menuReady);
 if(deferredToggle&&!transfer.active()&&canChange&&!action.active()&&!livearm::Active()&&!gearGesture){
  deferredToggle=false;RequestAction(p,kind,mode);
 }
}
VOID CALLBACK Timer(PVOID,BOOLEAN){
 if(!ready.load())return;
 const auto pulse=timerPulse.fetch_add(1);

 const bool busy=transferPending.load()||actionPending.load()||livearm::Active()||equipmentDirty.load()||gearPending.load()||livearm::holdLive.load()||nativeLightActive.load();
 if(!preparing.load()&&!transferPending.load()&&!livearm::Active()&&!livearm::fallbackHold.load()&&pulse%(busy?3u:15u)!=0)return;
 if(queued.exchange(true))return;

 const auto token=generation.load();
 SKSE::GetTaskInterface()->AddTask([token]{
  if(token==generation.load()&&ready.load())Tick();

queued=false;
 });
}
void Queue(Binding input=Binding::None,bool force=false){
 auto* tasks=SKSE::GetTaskInterface();if(!tasks)return;
 auto token=generation.load();
 tasks->AddTask([token,input,force](){
   if(token!=generation.load()||!ready.load())return;
   if(input==Binding::Transfer){RequestTransfer(RE::PlayerCharacter::GetSingleton());return;}
   if(input==Binding::Light||input==Binding::Refill){
     auto* p=RE::PlayerCharacter::GetSingleton();
     if(!Playable(p))return;
     const int kind=WornLantern(p);
     if(input==Binding::Refill){
      if(action.action!=ActionCue::Refill&&SwitchFor(p,kind)!=SwitchMode::Blocked){
       keyOil.queue(wornItem,Millis(Clock::now()));
       timerPulse=0;
      }
     }
     else RequestAction(p,kind,SwitchFor(p,kind));
     return;
   }
   Apply(force);
 });
}
void QueueMountPreview(){
 auto* tasks=SKSE::GetTaskInterface();if(!tasks||!ready.load())return;
 const auto token=generation.load();
 tasks->AddTask([token]{
  if(token!=generation.load()||!ready.load())return;
  PreviewMount(RE::PlayerCharacter::GetSingleton(),Clock::now());
 });
}
bool CaptureButton(RE::InputEvent* event){
 if(!menuOpen.load()||!event)return false;
 auto* b=event->AsButtonEvent();
 if(!b)return false;
 int key=-1;bool consumed;Binding target=Binding::None;
 {
  std::scoped_lock g(lock);
  consumed=capture.Feed(static_cast<int>(b->GetIDCode()),b->IsDown(),b->GetDevice()==RE::INPUT_DEVICE::kKeyboard);
  if(consumed){key=capture.Take();target=captureTarget;}
 }
 if(key>=2){
  Settings cfg;{std::scoped_lock g(lock);cfg=state.config;}
  keyCollision=!BindKey(cfg,target,key);if(!keyCollision.load())ChangeConfig(cfg);
 }
 return consumed;
}
bool __stdcall OnFrameworkInput(RE::InputEvent* event){return CaptureButton(event);}
class InputSink final:public RE::BSTEventSink<RE::InputEvent*> {
 public: RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* events,RE::BSTEventSource<RE::InputEvent*>*) override {
   if(!events)return RE::BSEventNotifyControl::kContinue;
   if(menuOpen.load()){
      if(!frameworkInput.load())for(auto* e=*events;e;e=e->next)if(CaptureButton(e))break;
      return RE::BSEventNotifyControl::kContinue;
   }
   if(!ready.load()||Paused())return RE::BSEventNotifyControl::kContinue;
   Settings cfg;{std::scoped_lock g(lock);cfg=state.config;}
   bool pressed=false;
   for(auto* e=*events;e;e=e->next){
    auto* b=e->AsButtonEvent();if(!b||!b->IsDown())continue;
    pressed=true;
    if(b->GetDevice()!=RE::INPUT_DEVICE::kKeyboard)continue;
    const int code=static_cast<int>(b->GetIDCode());
    const auto input=KeyAction(cfg,code);
    if(input!=Binding::None){
     Queue(input);return RE::BSEventNotifyControl::kContinue;
    }
   }
   if(pressed&&pending.load())Queue();
   return RE::BSEventNotifyControl::kContinue;
 }
};
InputSink sink;
void __stdcall OnMenu(SKSEMenuFramework::Model::EventType e){
 if(e==SKSEMenuFramework::Model::kOpenMenu)menuOpen=true;
 if(e==SKSEMenuFramework::Model::kCloseMenu){
  menuOpen=false;previewHud=false;sampleMode=0;{std::scoped_lock g(lock);capture.Cancel();}
  FlushSettings(true);if(pending.load())Queue();
 }
}
void __stdcall Render(){
 using namespace ImGuiMCP;
 Session active;bool armed,writeFailed;Binding target;
 {std::scoped_lock g(lock);active=state;armed=capture.armed;target=captureTarget;writeFailed=settingsWriteFailed;}
 Settings draft=active.config;
 TextUnformatted(Localize("Seven wearable lanterns / three mount presets / shared fuel tank","\353\236\234\355\204\264 7\354\242\205 / \354\236\245\354\260\251 \354\234\204\354\271\230 3\352\263\263 / \354\227\260\353\243\214 \352\263\265\354\234\240"));
 if(Button(Localize("Back Right###dwl_control_1","\353\222\244 \354\230\244\353\245\270\354\252\275###dwl_control_1")))draft.position=0;
 SameLine();if(Button(Localize("Front Right###dwl_control_2","\354\225\236 \354\230\244\353\245\270\354\252\275###dwl_control_2")))draft.position=1;
 SameLine();if(Button(Localize("Front Left###dwl_control_3","\354\225\236 \354\231\274\354\252\275###dwl_control_3")))draft.position=2;
 const char* positions[]={Localize("Back Right","\353\222\244 \354\230\244\353\245\270\354\252\275"),Localize("Front Right","\354\225\236 \354\230\244\353\245\270\354\252\275"),Localize("Front Left","\354\225\236 \354\231\274\354\252\275")};
 TextUnformatted(positions[Normalize(draft).position]);
 const auto keyText=std::string(Localize("Current toggle key: ","\355\230\204\354\236\254 \354\240\220\353\223\261\302\267\354\206\214\353\223\261 \355\202\244: "))+KeyLabel(active.config.hotkey);
 TextUnformatted(keyText.c_str());
 if(!oar::ready.load())TextUnformatted(Localize("Torch pose needs Open Animation Replacer 3.1.1 (using DWL pose).","횃불 모션에 OAR 3.1.1이 필요합니다. 현재 DWL 자세를 사용합니다."));
 else if(oar::native.load())TextUnformatted(Localize("OAR connected | Skyrim torch pose active","OAR 연결됨 · 스카이림 횃불 자세 사용 중"));
 else TextUnformatted(Localize("OAR connected | Torch pose ready","OAR 연결됨 · 횃불 자세 대기 중"));
 if((frameworkInput.load()||sinkReady.load())&&menuOpen.load()&&Button(armed&&target==Binding::Light?Localize("Restart key capture###dwl_key_capture","\355\202\244 \354\236\205\353\240\245 \353\213\244\354\213\234 \353\260\233\352\270\260###dwl_key_capture"):Localize("Rebind toggle key###dwl_key_capture","\354\240\220\353\223\261\302\267\354\206\214\353\223\261 \355\202\244 \353\263\200\352\262\275###dwl_key_capture"))){
  std::scoped_lock g(lock);captureTarget=Binding::Light;keyCollision=false;capture.Begin();
 }
 const auto carryText=std::string(Localize("Hand / belt key: ","손 ↔ 허리 전환 키: "))+KeyLabel(active.config.transferKey);
 TextUnformatted(carryText.c_str());
 if((frameworkInput.load()||sinkReady.load())&&menuOpen.load()&&
    Button(Localize("Rebind hand / belt key###dwl_transfer_key","손 ↔ 허리 전환 키 변경###dwl_transfer_key"))){
  std::scoped_lock g(lock);captureTarget=Binding::Transfer;keyCollision=false;capture.Begin();
 }
 if(armed){
  if(target==Binding::Refill)TextUnformatted(Localize("Binding manual refill","수동 기름 보충 키 입력 중"));
  if(target==Binding::Transfer)TextUnformatted(Localize("Binding hand / belt transfer","손 ↔ 허리 전환 키 입력 중"));
  TextUnformatted(Localize("Press the new key. Escape cancels. Do not use the framework menu key.","\354\203\210 \355\202\244\353\245\274 \353\210\204\353\245\264\354\204\270\354\232\224. Esc\353\241\234 \354\267\250\354\206\214\355\225\240 \354\210\230 \354\236\210\354\212\265\353\213\210\353\213\244. \355\224\204\353\240\210\354\236\204\354\233\214\355\201\254 \353\251\224\353\211\264 \355\202\244\353\212\224 \354\247\200\354\240\225\355\225\230\354\247\200 \353\247\210\354\204\270\354\232\224."));
  if(Button(Localize("Cancel capture###dwl_control_4","\355\202\244 \354\247\200\354\240\225 \354\267\250\354\206\214###dwl_control_4"))){std::scoped_lock g(lock);capture.Cancel();}
 }
 // Number input remains available even if an older SMF intercepts keyboard capture.
 int keyCode=draft.hotkey;
 if(InputInt(Localize("Toggle key (DX code / fallback)###dwl_control_5","\354\240\220\353\223\261\302\267\354\206\214\353\223\261 \355\202\244 (\353\214\200\354\262\264 DX \354\275\224\353\223\234)###dwl_control_5"),&keyCode,0,0,ImGuiInputTextFlags_EnterReturnsTrue))keyCollision=!BindKey(draft,Binding::Light,keyCode);
 int carryCode=draft.transferKey;
 if(InputInt(Localize("Hand / belt key (DX code)###dwl_carry_dx","손 ↔ 허리 전환 키 (DX 코드)###dwl_carry_dx"),&carryCode,0,0,ImGuiInputTextFlags_EnterReturnsTrue))keyCollision=!BindKey(draft,Binding::Transfer,carryCode);
 SliderInt(Localize("Burn time per oil (minutes)###dwl_control_6","\352\270\260\353\246\204 1\352\260\234 \354\202\254\354\232\251 \354\213\234\352\260\204 (\353\266\204)###dwl_control_6"),&draft.burnMinutes,1,180);
 Checkbox(Localize("Automatically refill when empty###dwl_control_7","\352\270\260\353\246\204\354\235\264 \353\226\250\354\226\264\354\247\200\353\251\264 \354\236\220\353\217\231 \353\263\264\354\266\251###dwl_control_7"),&draft.autoRefill);
 if(!draft.autoRefill){
  const auto label=std::string(Localize("Refill key: ","수동 기름 보충 키: "))+KeyLabel(draft.refillKey);
  TextUnformatted(label.c_str());
  if((frameworkInput.load()||sinkReady.load())&&menuOpen.load()&&
     Button(Localize("Rebind refill key###dwl_refill_key","기름 보충 키 변경###dwl_refill_key"))){
   std::scoped_lock g(lock);captureTarget=Binding::Refill;keyCollision=false;capture.Begin();
  }
  int refillCode=draft.refillKey;
  if(InputInt(Localize("Refill key (DX code)###dwl_refill_dx","기름 보충 키 (DX 코드)###dwl_refill_dx"),&refillCode,0,0,ImGuiInputTextFlags_EnterReturnsTrue))
   keyCollision=!BindKey(draft,Binding::Refill,refillCode);
  TextUnformatted(Localize("Uses one oil and keeps the current light state.","기름 1개를 사용합니다. 불은 켜거나 끄지 않습니다."));
 }
 if(keyCollision.load())TextUnformatted(Localize("Use different keys (DX 2-255).","기능마다 서로 다른 키를 지정하세요 (DX 2~255)."));
 SliderInt(Localize("Light range###dwl_control_8","\352\264\221\354\233\220 \353\262\224\354\234\204###dwl_control_8"),&draft.lightRadius,100,700);
 SliderInt(Localize("Light brightness###dwl_control_9","\352\264\221\354\233\220 \353\260\235\352\270\260###dwl_control_9"),&draft.lightBrightness,25,250,"%d%%");
 TextUnformatted(Localize("Brightness fades automatically below 30% fuel.","\353\202\250\354\235\200 \352\270\260\353\246\204\354\235\264 30% \353\257\270\353\247\214\354\235\264\353\251\264 \353\266\210\353\271\233\354\235\264 \354\236\220\353\217\231\354\234\274\353\241\234 \354\225\275\355\225\264\354\247\221\353\213\210\353\213\244."));
 if(Button(Localize("HUD Always###dwl_control_10","HUD \355\225\255\354\203\201 \355\221\234\354\213\234###dwl_control_10")))draft.hudMode=Always;
 SameLine();if(Button(Localize("HUD Events###dwl_control_11","HUD \354\235\264\353\262\244\355\212\270 \355\221\234\354\213\234###dwl_control_11")))draft.hudMode=EventOnly;
 SameLine();if(Button(Localize("HUD Off###dwl_control_12","HUD \354\210\250\352\271\200###dwl_control_12")))draft.hudMode=Off;
 SameLine();if(Button(Localize("HUD While Lit###dwl_control_13","HUD \354\240\220\353\223\261 \354\244\221 \355\221\234\354\213\234###dwl_control_13")))draft.hudMode=WhileLit;
 const char* modes[]={Localize("HUD always visible while worn","\353\236\234\355\204\264\354\235\204 \354\236\245\354\260\251\355\225\230\353\251\264 HUD\353\245\274 \355\225\255\354\203\201 \355\221\234\354\213\234\355\225\251\353\213\210\353\213\244."),Localize("HUD on equip, refill, ON / OFF and below 30%","\354\236\245\354\260\251\302\267\353\263\264\354\266\251\302\267\354\240\220\353\223\261\302\267\354\206\214\353\223\261, \353\230\220\353\212\224 \352\270\260\353\246\204\354\235\264 30% \353\257\270\353\247\214\354\234\274\353\241\234 \353\226\250\354\226\264\354\247\210 \353\225\214 HUD\353\245\274 \355\221\234\354\213\234\355\225\251\353\213\210\353\213\244."),Localize("HUD hidden","HUD\353\245\274 \354\210\250\352\271\201\353\213\210\353\213\244."),Localize("HUD while lit, with a slow fade after switching off","\354\240\220\353\223\261 \354\244\221\354\227\220 HUD\353\245\274 \355\221\234\354\213\234\355\225\230\352\263\240 \354\206\214\353\223\261\355\225\230\353\251\264 \354\204\234\354\204\234\355\236\210 \354\210\250\352\271\201\353\213\210\353\213\244.")};
 TextUnformatted(modes[Normalize(draft).hudMode]);
 SliderInt(Localize("HUD Events / OFF fade time (seconds)###dwl_control_14","HUD \354\235\264\353\262\244\355\212\270 \355\221\234\354\213\234 / \354\206\214\353\223\261 \355\216\230\354\235\264\353\223\234 \354\213\234\352\260\204 (\354\264\210)###dwl_control_14"),&draft.hudSeconds,1,30);
 TextUnformatted(Localize("Switching off: fully visible to invisible over this many seconds (Events / While Lit).","\354\247\201\354\240\221 \354\206\214\353\223\261\355\225\230\353\251\264 \354\204\244\354\240\225\355\225\234 \354\213\234\352\260\204 \353\217\231\354\225\210 HUD\352\260\200 \354\204\234\354\204\234\355\236\210 \354\202\254\353\235\274\354\247\221\353\213\210\353\213\244 (\354\235\264\353\262\244\355\212\270 / \354\240\220\353\223\261 \354\244\221)."));
 TextUnformatted(Localize("Other events: total display time, including their usual short fade.","\352\267\270 \354\231\270 \354\235\264\353\262\244\355\212\270\354\227\220\353\212\224 \353\201\235\354\235\230 \354\247\247\354\235\200 \355\216\230\354\235\264\353\223\234\353\245\274 \355\217\254\355\225\250\355\225\234 \354\240\204\354\262\264 \355\221\234\354\213\234 \354\213\234\352\260\204\354\236\205\353\213\210\353\213\244."));
 const bool xChanged=SliderInt(Localize("HUD horizontal position###dwl_control_15","HUD \352\260\200\353\241\234 \354\234\204\354\271\230###dwl_control_15"),&draft.hudX,0,100,"%d%%");
 const bool yChanged=SliderInt(Localize("HUD vertical position###dwl_control_16","HUD \354\204\270\353\241\234 \354\234\204\354\271\230###dwl_control_16"),&draft.hudY,0,100,"%d%%");
 bool preview=previewHud.load();
 if(Checkbox(Localize("Preview HUD position###dwl_control_17","HUD \354\234\204\354\271\230 \353\257\270\353\246\254\353\263\264\352\270\260###dwl_control_17"),&preview))previewHud=preview;
 if(xChanged||yChanged)previewHud=true;
 if(Button(Localize("HUD style: Vanilla###dwl_control_18","HUD \354\212\244\355\203\200\354\235\274: \353\260\224\353\213\220\353\235\274###dwl_control_18"))){draft.hudStyle=VanillaHud;previewHud=true;}
 SameLine();if(Button(Localize("Nordic###dwl_control_19","\353\205\270\353\245\264\353\224\225###dwl_control_19"))){draft.hudStyle=NordicHud;previewHud=true;}
 SameLine();if(Button(Localize("Custom HUD###dwl_custom_hud","커스텀 HUD###dwl_custom_hud"))){
  draft.hudStyle=CustomHud;previewHud=true;sampleMode=0;
 }
 if(draft.hudStyle==CustomHud){
  const auto status=customSkin.status.load();
  if(status==customhud::Status::MissingAPI)
   TextUnformatted(Localize("Vanilla fallback. Image API unavailable.","이미지 기능을 사용할 수 없어 바닐라 HUD를 표시합니다."));
  else if(status==customhud::Status::InvalidImage){
   TextUnformatted(Localize("Vanilla fallback. Check this PNG and restart the game.","바닐라 HUD로 대체했습니다. 아래 PNG를 확인하고 게임을 재시작하세요."));
   const int i=customSkin.failed.load();
   if(i>=0&&i<=customhud::Warning)TextUnformatted(customhud::paths[i]);
  }else{
   TextUnformatted(Localize("Custom HUD   /   Interface/DWL/HUD/","커스텀 HUD   /   Interface/DWL/HUD/"));
  }
  TextUnformatted(Localize("Edit layer sizes in HUD.ini. Restart Skyrim after PNG changes.","레이어 크기는 HUD.ini에서 조정하세요. PNG 변경 후에는 게임을 재시작하세요."));
  if(Button(Localize("Reload HUD.ini###dwl_hud_ini","HUD.ini 다시 읽기###dwl_hud_ini"))){
   customSkin.reloadLayout=true;previewHud=true;
  }
  SameLine();
  if(Button(Localize("Cycle preview###dwl_hud_sample","미리보기 전환###dwl_hud_sample"))){
   sampleMode=(sampleMode.load()+1)%4;previewHud=true;
  }
  SameLine();
  const char* sampleNames[]={Localize("Live","현재 상태"),"ON 75%","OFF 50%","ON 15%"};
  TextUnformatted(sampleNames[sampleMode.load()]);
 }else{
 sampleMode=0;
 const char* skins[]={Localize("Now using: Vanilla","\355\230\204\354\236\254 \354\212\244\355\203\200\354\235\274: \353\260\224\353\213\220\353\235\274"),Localize("Now using: Nordic","\355\230\204\354\236\254 \354\212\244\355\203\200\354\235\274: \353\205\270\353\245\264\353\224\225")};
 TextUnformatted(skins[Normalize(draft).hudStyle==NordicHud?1:0]);
 }
 const bool sizeChanged=SliderInt(Localize("HUD size###dwl_control_20","HUD \355\201\254\352\270\260###dwl_control_20"),&draft.hudScale,25,200,"%d%%");
 bool lengthChanged=false,heightChanged=false;
 if(draft.hudStyle!=CustomHud){
 lengthChanged=SliderInt(Localize("HUD gauge length###dwl_control_21","HUD \352\262\214\354\235\264\354\247\200 \352\270\270\354\235\264###dwl_control_21"),&draft.hudLength,30,250,"%d%%");
 heightChanged=SliderInt(Localize("HUD gauge height###dwl_control_22","HUD \352\262\214\354\235\264\354\247\200 \353\206\222\354\235\264###dwl_control_22"),&draft.hudHeight,25,300,"%d%%");
 if(Button(Localize("Reset gauge dimensions###dwl_control_23","\352\262\214\354\235\264\354\247\200 \355\201\254\352\270\260 \354\264\210\352\270\260\355\231\224###dwl_control_23"))){draft.hudLength=100;draft.hudHeight=100;previewHud=true;}
 }
 const bool textChanged=Checkbox(Localize("Show HUD text (title / ON / OFF)###dwl_control_24","HUD \352\270\200\354\236\220 \355\221\234\354\213\234 (\354\235\264\353\246\204 / \354\240\220\353\223\261\302\267\354\206\214\353\223\261)###dwl_control_24"),&draft.hudLabel);
 const bool valueChanged=Checkbox(Localize("Show fuel percentage###dwl_control_25","\353\202\250\354\235\200 \352\270\260\353\246\204\353\237\211 % \355\221\234\354\213\234###dwl_control_25"),&draft.hudPercent);
 if(sizeChanged||lengthChanged||heightChanged||textChanged||valueChanged)previewHud=true;

if(Button(Localize("Refill with one Lantern Oil###dwl_control_28","\353\236\234\355\204\264 \352\270\260\353\246\204 1\352\260\234\353\241\234 \353\263\264\354\266\251###dwl_control_28"))){refillRequested=true;}
 if(Button(Localize("Restore defaults###dwl_control_29","\352\270\260\353\263\270\352\260\222\354\234\274\353\241\234 \353\220\230\353\217\214\353\246\254\352\270\260###dwl_control_29")))draft=Settings{};
 if(draft!=active.config)ChangeConfig(draft);
 FlushSettings();
 if(writeFailed)TextUnformatted(Localize("INI write failed; settings still apply to this game session.","INI \355\214\214\354\235\274\354\227\220 \354\240\200\354\236\245\355\225\230\354\247\200 \353\252\273\355\226\210\354\212\265\353\213\210\353\213\244. \354\247\200\352\270\210 \354\213\244\355\226\211 \354\244\221\354\235\270 \352\262\214\354\236\204\354\227\220\353\212\224 \354\204\244\354\240\225\354\235\264 \354\240\201\354\232\251\353\220\251\353\213\210\353\213\244."));

char meter[16];std::snprintf(meter,sizeof(meter),"%u%%",FuelPercent(active.fuel,active.config));
 ProgressBar(static_cast<float>(active.fuel)/Capacity(active.config),ImVec2(180,0),meter);

}
void __stdcall DrawHud(){
 using namespace ImGuiMCP;
 if(!ready.load()||!hudScreenClear.load())return;
 Session view;HudTheme theme;float opacity=1.0f;const bool preview=menuOpen.load()&&previewHud.load();
 {
  std::scoped_lock g(lock);
  if(!preview){
   if(menuOpen.load()||!ready.load())return;
   const auto now=Clock::now();
   const auto left=[&](Clock::time_point end){return std::chrono::duration_cast<std::chrono::milliseconds>(end-now).count();};
   opacity=FuelHudOpacity(state.config,equipped,hudPlayable,state.lit,left(hudUntil),left(hudOffUntil),hudOffDurationMs);
  }
  view=state;theme=ResizeFuelGauge(HudThemeFor(view.config.hudStyle),view.config.hudLength,view.config.hudHeight);
  theme.title=Localize("Lantern","\353\236\234\355\204\264");theme.on=Localize("ON","\354\240\220\353\223\261");theme.off=Localize("OFF","\354\206\214\353\223\261");
 }
 if(opacity<=0.0f)return;
 if(!preview&&SKSEMenuFramework::IsAnyBlockingWindowOpened())return;
 auto* io=GetIO();
 auto* draw=GetForegroundDrawList();
 if(!io||!draw||io->DisplaySize.x<240||io->DisplaySize.y<160)return;
 bool custom=false;
 if(view.config.hudStyle==CustomHud){
  static const bool available=GetMenuFrameworkFunction<FARPROC>("LoadTexture")&&
    GetMenuFrameworkFunction<FARPROC>("ImDrawList_AddImage");
  custom=customSkin.Prepare(available,customhud::CheckPng,[](const char* path){
   return SKSEMenuFramework::LoadTexture(path);
  });
  if(custom){
   theme.width=customSkin.layout.width;theme.height=customSkin.layout.height;
   opacity*=customSkin.layout.opacity/255.f;
   if(preview){
    const int mode=sampleMode.load();
    if(mode){
     view.lit=mode!=2;
     view.fuel=Capacity(view.config)/100u*(mode==1?75u:mode==2?50u:15u);
    }
   }
  }
 }
 const auto number=FuelNumberSlot(view.config.hudStyle,theme);
 const float scale=std::min({std::clamp(io->DisplaySize.y/1080.0f,0.85f,1.65f)*HudScaleFactor(view.config.hudScale,theme.scale),
  (io->DisplaySize.x-16.0f)/theme.width,(io->DisplaySize.y-16.0f)/theme.height});
 const auto anchor=HudAnchor(io->DisplaySize.x,io->DisplaySize.y,theme.width*scale,theme.height*scale,view.config);
 const auto xy=[=](float x,float y){return ImVec2(anchor.x+x*scale,anchor.y+y*scale);};
 const float fraction=std::clamp(static_cast<float>(view.fuel)/Capacity(view.config),0.f,1.f);
 const auto color=[opacity](HudColor c){return IM_COL32(c.r,c.g,c.b,static_cast<unsigned>(c.a*opacity));};
 const auto rect=[&](float x1,float y1,float x2,float y2,HudColor c,float r){
  if(x2>x1&&y2>y1)ImDrawListManager::AddRectFilled(draw,xy(x1,y1),xy(x2,y2),color(c),r*scale,0);
 };
 const auto gradient=[&](float x1,float y1,float x2,float y2,HudColor u,HudColor d){
  if(x2<=x1||y2<=y1)return;
  if(GetMenuFrameworkFunction<FARPROC>("ImDrawList_AddRectFilledMultiColor"))
   ImDrawListManager::AddRectFilledMultiColor(draw,xy(x1,y1),xy(x2,y2),color(u),color(u),color(d),color(d));
  else rect(x1,y1,x2,y2,u,0);
 };
 const bool nordic=view.config.hudStyle==NordicHud;
 const bool clip=GetMenuFrameworkFunction<FARPROC>("ImDrawList_PushClipRect")&&GetMenuFrameworkFunction<FARPROC>("ImDrawList_PopClipRect");
 const float w=static_cast<float>(theme.width);
 const float headerBottom=theme.barY-3.f;
 const auto cap=[&](MeterPoint tip,MeterPoint upper,MeterPoint lower,HudColor ink){
   if(GetMenuFrameworkFunction<FARPROC>("ImDrawList_AddTriangleFilled")){
    if(tip.x>upper.x)std::swap(upper,lower);
    ImDrawListManager::AddTriangleFilled(draw,xy(tip.x,tip.y),xy(upper.x,upper.y),xy(lower.x,lower.y),color(ink));return;
   }
   const float step=std::max(.25f,.55f/scale);
   for(float y=upper.y;y<lower.y;y+=step){
    const float z=std::min(y+step,lower.y);
    const float x=tip.x+(upper.x-tip.x)*std::abs((y+z)*.5f-tip.y)/(tip.y-upper.y);
    rect(std::min(x,upper.x),y,std::max(x,upper.x),z,ink,0);
   }
  };
 if(custom){
  customhud::Paint(customSkin.layout,view.lit,fraction,[&](customhud::Layer layer,const customhud::Part& p,float u){
   // Crop the destination and UV together so the fill pattern never stretches.
   ImDrawListManager::AddImage(draw,customSkin.texture[layer],xy(p.x,p.y),xy(p.x+p.w*u,p.y+p.h),
                              ImVec2{0.f,0.f},ImVec2{u,1.f},color(p.tint));
  });
 }else if(nordic)PaintNordicFuel(theme,BuildNordicMeter(theme,fraction),rect,cap,gradient);
 else PaintVanillaFuel(theme,fraction,rect,cap,gradient);
 const float x=nordic?7.f:10.f,y=2.f;
 if(!custom)PaintHudFlask(theme,x,y,view.lit,nordic,rect);
 const auto textIn=[&](ImVec2 lo,ImVec2 hi,const std::string& label,bool alignRight,HudColor ink,float size){
  if(label.empty()||hi.x<=lo.x||hi.y<=lo.y)return;
  ImVec2 at=lo;
  if(clip)ImDrawListManager::PushClipRect(draw,lo,hi,true);
  if(GetMenuFrameworkFunction<FARPROC>("ImDrawList_AddText_FontPtr")){
   float font=std::min(size*scale,hi.y-lo.y);
   if(GetMenuFrameworkFunction<FARPROC>("igGetFont")&&GetMenuFrameworkFunction<FARPROC>("ImFont_CalcTextSizeA")){
    ImVec2 extent{};
    if(auto* face=GetFont()){
     GetMenuFrameworkFunction<void (*)(ImVec2*,ImFont*,float,float,float,const char*,const char*,const char**)>("ImFont_CalcTextSizeA")(&extent,face,font,100000.f,0.f,label.c_str(),nullptr,nullptr);
     if(extent.x>0.f){
      const float ratio=std::clamp((hi.x-lo.x-.2f)/extent.x,0.f,1.f);
      font*=ratio;
      if(alignRight)at.x=std::max(lo.x,hi.x-extent.x*ratio);
     }
    }
   }
   const ImVec4 fine(lo.x,lo.y,hi.x,hi.y);
   if(font>=1.f)ImDrawListManager::AddText(draw,nullptr,font,at,color(ink),label.c_str(),nullptr,0.f,&fine);
  }else if(clip&&scale>=.85f){
   if(alignRight)if(auto measure=GetMenuFrameworkFunction<void(*)(ImVec2*,const char*,const char*,bool,float)>("igCalcTextSize")){
    ImVec2 extent{};measure(&extent,label.c_str(),nullptr,false,0.f);
    at.x=std::max(lo.x,hi.x-extent.x);
   }
   ImDrawListManager::AddText(draw,at,color(ink),label.c_str());
  }
  if(clip)ImDrawListManager::PopClipRect(draw);
 };
 const auto title=HudReadout(view.config.hudLabel,false,theme,view.lit,0);
 if(custom){
  const auto print=[&](customhud::Layer i,const std::string& value,bool right){
   const auto& p=customSkin.layout.parts[i];
   textIn(xy(p.x,p.y),xy(p.x+p.w,p.y+p.h),value,right,p.tint,static_cast<float>(p.font));
  };
  print(customhud::Label,title,false);
  if(view.config.hudPercent)print(customhud::Percent,HudReadout(false,true,theme,view.lit,FuelPercent(view.fuel,view.config)),true);
  return;
 }
 const float titleRight=view.config.hudPercent?std::min(w-3.f,number.x-3.f):w-3.f;
 textIn(xy(x+(nordic?20.f:13.f),y),xy(titleRight,headerBottom),title,false,theme.label,13.f);
 if(view.config.hudPercent){
  const auto fuel=HudReadout(false,true,theme,view.lit,FuelPercent(view.fuel,view.config));
  textIn(xy(number.x,number.y),xy(number.right,number.bottom),fuel,true,theme.label,13.f);
 }
}

void RegisterMenu(){
 if(!SKSEMenuFramework::IsInstalled()||!GetMenuFrameworkModule())return;
 if(!GetMenuFrameworkFunction<SKSEMenuFramework::Model::RegisterEventFuction>("RegisterEventPriority")||!GetMenuFrameworkFunction<SKSEMenuFramework::Model::AddSectionItemFunction>("AddSectionItem")){return;}
 static auto* listener=SKSEMenuFramework::AddEvent(OnMenu,0.0f);(void)listener;
 // The upstream exported name intentionally spells Input as Inpout.
 if(GetMenuFrameworkFunction<SKSEMenuFramework::Model::RegisterInputEventFuction>("RegisterInpoutEvent")){
  static auto* inputs=SKSEMenuFramework::AddInputEvent(OnFrameworkInput);
  frameworkInput=inputs!=nullptr;
 }
 if(GetMenuFrameworkFunction<SKSEMenuFramework::Model::RegisterHudElementFuction>("RegisterHudElement")&&
    GetMenuFrameworkFunction<FARPROC>("igGetIO")&&GetMenuFrameworkFunction<FARPROC>("igGetForegroundDrawList_Nil")&&
    GetMenuFrameworkFunction<FARPROC>("ImDrawList_AddRectFilled")&&GetMenuFrameworkFunction<FARPROC>("ImDrawList_AddText_Vec2")){
  static auto* hud=SKSEMenuFramework::AddHudElement(DrawHud);(void)hud;
 }
 SKSEMenuFramework::SetSection("Dynamic Wearable Lantern");SKSEMenuFramework::AddSectionItem(Localize("Lantern settings","\353\236\234\355\204\264 \354\204\244\354\240\225"),Render);
}
void ResetTransient(){
 torchGraph={};oar::flags=0;oar::native=false;
 FinishTransfer();retryMotion.reset();keyCollision=false;keyOil={};
 modes={};wornItem=-1;ClearRequest();
 hudScreenClear=false;

 FlushSettings(true);lastEmptyNotification={};previewHud=false;livearm::SetHold(nullptr,false);
 StopAction(true);DropGearGesture();equipmentDirty=false;equipObserved=false;lastLanternKind=-1;lastFlameKind=-2;lastFlameLit=false;flameNextCheck={};
 mountAttemptKind=mountAttemptPosition=-1;
 ++generation;ready=false;menuOpen=false;pending=false;needsRefresh=false;refillRequested=false;
 nativeLight.Clear();nativeLightActive=false;
 std::scoped_lock g(lock);
 capture.Cancel();restore.reset();equipped=false;hudPlayable=false;hudUntil={};hudOffUntil={};hudOffDurationMs=0;lastTick={};wasBurning=false;
}
void BeginSession(){
 {
  std::scoped_lock g(lock);
  // Profile settings were loaded at plugin startup. A new or older save
  // must not replace them (especially while an INI write is retrying).
  state.ResetGameplay();capture.Cancel();
  if(restore){state.Restore(restore->fuel,restore->lit==1);restore.reset();}
 }
 if(auto* old=Form<RE::TESGlobal>(0x811))old->value=0.0f; // retire old OAR selector
 ready=true;menuOpen=false;pending=true;needsRefresh=true;Queue(Binding::None,true);
}
void Save(SKSE::SerializationInterface* io){
 if(!ready.load())return;
 FlushSettings(true);
 std::scoped_lock g(lock);
 io->WriteRecord(kModeRecord,1,modes.flips);
 io->WriteRecord(kFuelRecord,1,SaveData{state.fuel,state.lit?1u:0u});
}
void Load(SKSE::SerializationInterface* io){
 std::scoped_lock g(lock);
 std::uint32_t type,version,len;
 while(io->GetNextRecordInfo(type,version,len)){
  if(type==kModeRecord&&version==1&&len==sizeof(modes.flips)){
   std::uint32_t bits=0;
   if(io->ReadRecordData(bits)==sizeof(bits))modes.flips=bits&((1u<<(2*kLanternKinds))-1u);
   continue;
  }
  if(type!=kFuelRecord||version!=1||len!=sizeof(SaveData))continue;
  SaveData data{};
  if(io->ReadRecordData(data)==sizeof(data)&&data.lit<=1)restore=data;
 }
}
void Message(SKSE::MessagingInterface::Message* m){if(!m)return;switch(m->type){
 case SKSE::MessagingInterface::kPostLoad:oar::Connect();break;
 case SKSE::MessagingInterface::kPostPostLoad:RegisterMenu();break;
 case SKSE::MessagingInterface::kInputLoaded:if(auto* input=RE::BSInputDeviceManager::GetSingleton();input&&!sinkReady.exchange(true))input->AddEventSink(&sink);break;
 case SKSE::MessagingInterface::kDataLoaded:
  if(auto* ui=RE::UI::GetSingleton())ui->AddEventSink<RE::MenuOpenCloseEvent>(&hudMenuEvents);
  livearm::Install();
  if(auto* events=RE::ScriptEventSourceHolder::GetSingleton())events->AddEventSink(&equipListener);
  InstallMerchantOil(plugin);
  if(auto* h=RE::TESDataHandler::GetSingleton()){
   auto* oil=h->LookupForm<RE::TESObjectMISC>(oilLocal,plugin);
   auto* vanilla=RE::TESForm::LookupByID<RE::IngredientItem>(0x000F11C0);
   if(oil&&vanilla){if(const auto* path=vanilla->GetModel();path&&*path)oil->SetModel(path);}
  }
  {int position;{std::scoped_lock g(lock);position=state.config.position;}PrimeModels(position);}break;
 case SKSE::MessagingInterface::kPreLoadGame:ResetTransient();break;
 case SKSE::MessagingInterface::kPostLoadGame:if(m->data)BeginSession();break;
 case SKSE::MessagingInterface::kNewGame:ResetTransient();BeginSession();break;
 default:break;
 }}
}
// Explicit version list, zero-terminated. Address Library is still used
// internally, but the DLL is not compatible with arbitrary game layouts.
extern "C" __declspec(dllexport) constinit SKSE::PluginVersionData SKSEPlugin_Version=[](){
 SKSE::PluginVersionData info{};
 info.PluginName("DWL");
 info.PluginVersion(REL::Version{DWL_VERSION});
 info.CompatibleVersions({kDwlGame});
 info.UsesStructsPost629(kRefDelta==8);
 return info;
}();
extern "C" __declspec(dllexport) bool SKSEPlugin_Query(const SKSE::QueryInterface* skse,SKSE::PluginInfo* info){
 if(!info)return false;
 info->infoVersion=SKSE::PluginInfo::kVersion;
 info->name=SKSEPlugin_Version.pluginName;
 info->version=SKSEPlugin_Version.pluginVersion;
 return skse&&!skse->IsEditor()&&skse->RuntimeVersion()==kDwlGame;
}
SKSEPluginLoad(const SKSE::LoadInterface* skse){
 if(!skse||skse->IsEditor()||skse->RuntimeVersion()!=kDwlGame)return false;
 SKSE::Init(skse);ini=std::filesystem::absolute(L"Data/SKSE/Plugins/DWL.ini").wstring();
 const auto languageIni=std::filesystem::path(ini).parent_path()/L"DWL_Language.ini";
 koreanUi=GetPrivateProfileIntW(L"DWL",L"Korean",0,languageIni.c_str())==1;

 {std::scoped_lock g(lock);state.Load(ReadSettings());}
 auto* m=SKSE::GetMessagingInterface();
 auto* serialization=SKSE::GetSerializationInterface();
 if(!m||!SKSE::GetTaskInterface()||!serialization)return false;
 if(!CreateTimerQueueTimer(&tickTimer,nullptr,Timer,nullptr,16,16,WT_EXECUTEDEFAULT))return false;
 if(!m->RegisterListener(Message)){DeleteTimerQueueTimer(nullptr,tickTimer,INVALID_HANDLE_VALUE);return false;}
 serialization->SetUniqueID(kSerializationID);
 serialization->SetSaveCallback(Save);
 serialization->SetLoadCallback(Load);
 serialization->SetRevertCallback([](SKSE::SerializationInterface*){ResetTransient();});
 return true;
}
