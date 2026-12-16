#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <Windows.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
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
#include "LanternCue.h"
#include "LiveArmOverlay.h"
#include "MerchantStock.h"
#include "NativeLanternLight.h"
#include "RigidHeldDisplay.h"
#include "MountPlacement.h"
#include "EmbeddedFlame.h"
#include "HeldLantern.h"
#include "SKSEMenuFramework.h"

namespace {
using namespace dwl;
constexpr auto plugin="DynamicWearableLantern.esp";
constexpr RE::FormID oilLocal=0x80C, igniteSoundLocal=0x80E, snuffSoundLocal=0x80F;
int lastLanternKind=-1;
std::atomic_size_t stockedVendorBases{0};
std::mutex lock,settingsIO;
Session state;
NativeLanternLight nativeLight;
RigidHeldDisplay rigidDisplay;
std::atomic<RigidHeldDisplay::Status> rigidStatus{RigidHeldDisplay::Status::Off};
std::atomic_bool nativeLightActive{false}, frameworkInput{false}, previewHud{false};
enum class FlameStatus{NoLantern,Missing,OldMesh,Hidden,Shown,Blocked};
std::atomic<FlameStatus> flameStatus{FlameStatus::NoLantern};
Capture capture;
std::wstring ini;
std::atomic_bool ready{false}, menuOpen{false}, pending{false}, needsRefresh{false}, sinkReady{false};
std::atomic_uint64_t generation{0};
using Clock=std::chrono::steady_clock;
enum class MountFeedback { Unworn, Requested, Paused, Unsafe, WaitingClone, Verified, Incompatible };
std::atomic<MountFeedback> mountFeedback{MountFeedback::Unworn};
// Only the SKSE game queue mutates this bounded refresh transaction.
int mountAttemptKind=-1,mountAttemptPosition=-1;
enum class MountAttempt { Fresh, ObserveMoved, ObserveReset };
MountAttempt mountAttempt=MountAttempt::Fresh;
Clock::time_point mountReviewAt{};
const char* MountFeedbackText(){
 switch(mountFeedback.load()){
 case MountFeedback::Paused:return Localize("Mount update: game paused. Resume Game or close the menu.","\354\236\245\354\260\251 \354\234\204\354\271\230 \353\263\200\352\262\275: \354\235\274\354\213\234 \354\240\225\354\247\200 \354\244\221\354\236\205\353\213\210\353\213\244. \352\262\214\354\236\204\354\235\204 \354\236\254\352\260\234\355\225\230\352\261\260\353\202\230 \353\251\224\353\211\264\353\245\274 \353\213\253\354\234\274\354\204\270\354\232\224.");
 case MountFeedback::Unsafe:return Localize("Mount update: waiting for a safe player state.","\354\236\245\354\260\251 \354\234\204\354\271\230 \353\263\200\352\262\275: \353\263\200\352\262\275\355\225\240 \354\210\230 \354\236\210\353\212\224 \354\203\201\355\203\234\353\245\274 \352\270\260\353\213\244\353\246\254\353\212\224 \354\244\221\354\236\205\353\213\210\353\213\244.");
 case MountFeedback::WaitingClone:return Localize("Mount update: checking the worn lantern model.","\354\236\245\354\260\251 \354\234\204\354\271\230 \353\263\200\352\262\275: \354\236\245\354\260\251 \354\244\221\354\235\270 \353\236\234\355\204\264 \353\252\250\353\215\270\354\235\204 \355\231\225\354\235\270\355\225\230\353\212\224 \354\244\221\354\236\205\353\213\210\353\213\244.");
 case MountFeedback::Verified:return Localize("Mount update: worn model reached the selected position.","\354\236\245\354\260\251 \354\234\204\354\271\230 \353\263\200\352\262\275: \353\236\234\355\204\264\354\235\204 \354\204\240\355\203\235\355\225\234 \354\234\204\354\271\230\353\241\234 \354\230\256\352\262\274\354\212\265\353\213\210\353\213\244.");
 case MountFeedback::Incompatible:return Localize("Mount update: worn rig did not reach the selected position. Check for old mesh overrides.","\354\236\245\354\260\251 \354\234\204\354\271\230 \353\263\200\352\262\275 \354\213\244\355\214\250. \354\235\264\354\240\204 \353\251\224\354\213\234\352\260\200 \353\215\256\354\226\264\354\223\260\352\263\240 \354\236\210\353\212\224\354\247\200 \355\231\225\354\235\270\355\225\230\354\204\270\354\232\224.");
 case MountFeedback::Requested:return Localize("Mount update: queued.","\354\236\245\354\260\251 \354\234\204\354\271\230 \353\263\200\352\262\275: \354\240\201\354\232\251 \353\214\200\352\270\260 \354\244\221\354\236\205\353\213\210\353\213\244.");
 default:return Localize("Mount update: preset saved for the next equip.","\354\236\245\354\260\251 \354\234\204\354\271\230 \353\263\200\352\262\275: \353\213\244\354\235\214 \354\236\245\354\260\251\354\227\220 \354\240\201\354\232\251\355\225\240 \354\234\204\354\271\230\353\245\274 \354\240\200\354\236\245\355\226\210\354\212\265\353\213\210\353\213\244.");
 }
}
std::atomic_bool queued{false}, refillRequested{false}, actionPending{false}, equipmentDirty{false}, gearPending{false};
struct GearGesture {MotionVerb verb;int kind;bool held;Clock::time_point earliest,expires;};
std::optional<GearGesture> gearGesture;
bool deferredToggle=false;
std::atomic_uint timerPulse{0};
LanternCue action;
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
std::string status=Localize("Load a game first.","\353\250\274\354\240\200 \352\262\214\354\236\204\354\235\204 \353\266\210\353\237\254\354\230\244\354\204\270\354\232\224.");
void Status(std::string s){std::scoped_lock g(lock);status=std::move(s);}
Settings ReadSettings(){
 auto get=[](const wchar_t* k,int d){return static_cast<int>(GetPrivateProfileIntW(L"Runtime",k,GetPrivateProfileIntW(L"DWL",k,d,ini.c_str()),ini.c_str()));};
 return Normalize({get(L"Position",0),get(L"Hotkey",38),get(L"BurnMinutes",30),get(L"AutoRefill",1)!=0,get(L"HudMode",1),get(L"HudSeconds",5),get(L"HudX",1),get(L"HudY",94),get(L"LightRadius",380),get(L"LightBrightness",135),get(L"HudStyle",VanillaHud),get(L"HudScale",100),get(L"HudLabel",1)!=0,get(L"HudPercent",1)!=0,get(L"HudLength",100),get(L"HudHeight",100),get(L"RigidHeldBody",1)!=0});
}
bool WriteSettings(Settings s){
 std::wstring section;
 auto put=[&](const wchar_t* k,int value){section+=k;section+=L'=';section+=std::to_wstring(value);section.push_back(L'\0');};
 put(L"Position",s.position);put(L"Hotkey",s.hotkey);put(L"BurnMinutes",s.burnMinutes);
 put(L"AutoRefill",s.autoRefill);put(L"HudMode",s.hudMode);put(L"HudSeconds",s.hudSeconds);put(L"HudX",s.hudX);put(L"HudY",s.hudY);put(L"LightRadius",s.lightRadius);put(L"LightBrightness",s.lightBrightness);put(L"HudStyle",s.hudStyle);put(L"HudScale",s.hudScale);put(L"HudLabel",s.hudLabel);put(L"HudPercent",s.hudPercent);put(L"HudLength",s.hudLength);put(L"HudHeight",s.hudHeight);put(L"RigidHeldBody",s.rigidHeldBody);section.push_back(L'\0');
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
  if(mountChanged){pending=true;mountFeedback=MountFeedback::Requested;}
  if(draft.hudMode!=state.config.hudMode){hudOffUntil={};hudUntil={};}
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
int WornLantern(RE::PlayerCharacter* player){
 if(!player)return -1;
 for(int kind=kLanternKinds;kind<2*kLanternKinds;++kind){
  if(auto* armor=Form<RE::TESObjectARMO>(PresentationArmor(kind));armor&&player->GetWornArmor(armor->GetFormID())==armor){
   // Equipment identity must not depend on a render clone being visible or rebuilt.
   // Flame/light and pose have their own third-person exact-rig checks.
   return kind;
  }
 }
 for(int kind=0;kind<kLanternKinds;++kind){
  if(auto* armor=Form<RE::TESObjectARMO>(lanternFamilies[kind].armor);armor&&player->GetWornArmor(armor->GetFormID())==armor)return kind;
 }
 return -1;
}
bool Paused(){auto* ui=RE::UI::GetSingleton();return !ui||ui->GameIsPaused()||ui->IsMenuOpen("Console")||ui->IsMenuOpen("Main Menu")||ui->IsMenuOpen("Loading Menu")||ui->IsMenuOpen("Dialogue Menu")||ui->IsMenuOpen("DialogueMenu");}
bool SafeModelRefresh(RE::PlayerCharacter* p){return p&&p->Get3D(false)&&!p->IsDead()&&!p->IsOnMount()&&!p->IsInCombat()&&!p->IsSwimming()&&!Paused();}
bool SafeRefresh(RE::PlayerCharacter* p){return SafeModelRefresh(p)&&!menuOpen.load();}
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
 if(Paused()){pending=true;mountFeedback=MountFeedback::Paused;return;}
 if(livearm::Active()||action.active()||(worn>=0&&!SafeModelRefresh(p))){pending=true;mountFeedback=MountFeedback::Unsafe;return;}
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
 if(!anyForm){Status(Localize("DWL ESP / forms missing. Check mod installation.","DWL ESP \353\230\220\353\212\224 \353\240\210\354\275\224\353\223\234\353\245\274 \354\260\276\354\235\204 \354\210\230 \354\227\206\354\212\265\353\213\210\353\213\244. \353\252\250\353\223\234 \354\204\244\354\271\230 \354\203\201\355\203\234\353\245\274 \355\231\225\354\235\270\355\225\230\354\204\270\354\232\224."));needsRefresh=false;return;}
 const int pos=snapshot.config.position;
 if(worn<0||IsHeldKind(worn)){needsRefresh=false;mountAttemptKind=-1;mountFeedback=MountFeedback::Unworn;return;}
 if(changed||force||mountAttemptKind!=worn||mountAttemptPosition!=pos){
  mountAttemptKind=worn;mountAttemptPosition=pos;mountAttempt=MountAttempt::Fresh;
 }
 auto* armor=Form<RE::TESObjectARMO>(lanternFamilies[worn].armor);
 auto* addon=Form<RE::TESObjectARMA>(lanternFamilies[worn].addon);
 const auto now=Clock::now();
 // Check the actual equipped bones. A successful ARMA SetModel says
 // nothing about the existing BipedAnim clone surviving a path change.
 if(mountAttempt==MountAttempt::ObserveMoved&&now<mountReviewAt){needsRefresh=true;return;}
 if(ApplyLiveMount(p,armor,addon,worn,pos,false)){
  needsRefresh=false;mountFeedback=MountFeedback::Verified;flameNextCheck={};return;
 }
 if(mountAttempt==MountAttempt::Fresh&&ApplyLiveMount(p,armor,addon,worn,pos,true)){
  mountAttempt=MountAttempt::ObserveMoved;mountReviewAt=now+std::chrono::milliseconds(90);
  mountFeedback=MountFeedback::WaitingClone;needsRefresh=true;flameNextCheck={};return;
 }
 if(mountAttempt!=MountAttempt::ObserveReset){
  // One fallback for legacy/incomplete clones. Do not churn mannequin,
  // armor inventory or unrelated equip slots, and never loop player resets.
  mountAttempt=MountAttempt::ObserveReset;mountReviewAt=now+std::chrono::milliseconds(950);
  nativeLight.Clear();nativeLightActive=false;
  p->DoReset3D(false);flameNextCheck={};
 }
 if(now<mountReviewAt){needsRefresh=true;mountFeedback=MountFeedback::WaitingClone;}
 else{needsRefresh=false;mountFeedback=MountFeedback::Incompatible;}

}
// Inventory, equipment and model operations stay on Skyrim's game thread.
bool ConsumeOil(RE::PlayerCharacter* p){
 auto* h=RE::TESDataHandler::GetSingleton();
 auto* oil=h?h->LookupForm<RE::TESObjectMISC>(oilLocal,plugin):nullptr;
 if(!oil)return false;
 auto count=[&]{
  const auto items=p->GetInventoryCounts([&](RE::TESBoundObject& item){return &item==oil;});
  const auto it=items.find(oil);return it==items.end()?0:it->second;
 };
 const auto before=count();
 if(before<=0)return false;
 p->RemoveItem(oil,1,RE::ITEM_REMOVE_REASON::kRemove,nullptr,nullptr);
 return count()<before;
}
void RevealHud(Clock::time_point now){hudOffUntil={};hudUntil=now+std::chrono::milliseconds(HudDisplayDurationMs(state.config));} // lock held
std::int64_t Millis(Clock::time_point now){
 return std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
}
// Locomotion deliberately does NOT gate the overlay: the opposite arm and
// the lower body remain entirely under the active behavior (idle/walk/run).
bool AnimSafe(RE::PlayerCharacter* actor){
 if(!SafeRefresh(actor)||actor->IsWeaponDrawn())return false;
 auto* camera=RE::PlayerCamera::GetSingleton();
 return camera&&!camera->IsInFirstPerson();
}
bool WristOnlyWhileDrawn(RE::PlayerCharacter* actor){
 // The lantern grip is its own node: combat must not reset it just because
 // an arm animation would be unsafe. Respect true view/equipment changes.
 if(!actor||!actor->Get3D(false)||actor->IsDead()||actor->IsOnMount()||
    actor->IsSwimming()||Paused()||menuOpen.load()||!actor->IsWeaponDrawn())return false;
 auto* camera=RE::PlayerCamera::GetSingleton();
 if(!camera||camera->IsInFirstPerson())return false;
 auto* right=actor->GetEquippedObject(false);
 const auto* w=right?right->As<RE::TESObjectWEAP>():nullptr;
 return w&&(w->IsOneHandedSword()||w->IsOneHandedDagger()||w->IsOneHandedAxe()||w->IsOneHandedMace());
}
bool StartArmMotion(RE::PlayerCharacter* actor,int position,MotionVerb verb,bool held=false){
 const bool carries=held||IsHeldKind(WornLantern(actor));
 const bool lightCue=verb==MotionVerb::Ignite||verb==MotionVerb::Snuff;
 const int pose=carries?(lightCue?kHeldActionPosition:kHeldArmPosition):position;
 return AnimSafe(actor)&&livearm::Begin(actor->Get3D(false),pose,verb,Clock::now());
}
void DropGearGesture(){gearGesture.reset();gearPending=false;}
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
  livearm::Cancel();deferredToggle=false;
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
 Status(Localize("Lantern is empty. Refill it with Lantern Oil.","\353\236\234\355\204\264 \352\270\260\353\246\204\354\235\264 \354\227\206\354\212\265\353\213\210\353\213\244. \352\270\260\353\246\204\354\235\204 \353\263\264\354\266\251\355\225\230\354\204\270\354\232\224."));
 const auto now=Clock::now();
 if(lastEmptyNotification!=Clock::time_point{}&&now-lastEmptyNotification<std::chrono::milliseconds(700))return;
 lastEmptyNotification=now;
 // UTF-8 escaped independently of MSVC's source and execution code page.
 RE::DebugNotification(Localize("Not enough lantern oil.","\352\270\260\353\246\204\354\235\264 \353\266\200\354\241\261\355\225\251\353\213\210\353\213\244."));
}
void RequestAction(RE::PlayerCharacter* actor){
 if(action.active())return;
 if(livearm::Active()||gearGesture.has_value()||WornLantern(actor)!=lastLanternKind){deferredToggle=true;return;}
 bool lit,empty,autoRefill;int position;
 {std::scoped_lock g(lock);lit=state.lit;empty=!state.fuel;autoRefill=state.config.autoRefill;position=state.config.position;}
 if(!lit&&empty&&!autoRefill){NotifyEmptyFuel();return;}
 if(!lit&&empty){
  auto* data=RE::TESDataHandler::GetSingleton();
  auto* oil=data?data->LookupForm<RE::TESObjectMISC>(oilLocal,plugin):nullptr;
  if(!oil){Status(Localize("Lantern Oil form missing.","\353\236\234\355\204\264 \352\270\260\353\246\204 \353\240\210\354\275\224\353\223\234\353\245\274 \354\260\276\354\235\204 \354\210\230 \354\227\206\354\212\265\353\213\210\353\213\244."));return;}
  const auto inventory=actor->GetInventoryCounts([&](RE::TESBoundObject& item){return &item==oil;});
  const auto it=inventory.find(oil);
  if(it==inventory.end()||it->second<=0){NotifyEmptyFuel();return;}
 }
 const auto cue=lit?ActionCue::Snuff:ActionCue::Ignite;
 action.begin(cue,Millis(Clock::now()));actionPending=true;
 action.waitForMarker=StartArmMotion(actor,position,lit?MotionVerb::Snuff:MotionVerb::Ignite);
 action.marker=action.waitForMarker; // Native gesture uses the same steady clock as the sound/light cue.
 if(!action.waitForMarker){
  action.markAudio(Millis(Clock::now()));PlayActionSound(actor,cue);
 }
}
bool Refill(RE::PlayerCharacter* p, bool relight){
 if(!ConsumeOil(p)){Status(Localize("No Lantern Oil in inventory.","\354\206\214\354\247\200\355\222\210\354\227\220 \353\236\234\355\204\264 \352\270\260\353\246\204\354\235\264 \354\227\206\354\212\265\353\213\210\353\213\244."));return false;}
 {std::scoped_lock g(lock);state.Refill();if(relight)state.lit=true;RevealHud(Clock::now());}
 Status(Localize("Refilled with 1 Lantern Oil.","\353\236\234\355\204\264 \352\270\260\353\246\204 1\352\260\234\353\245\274 \354\202\254\354\232\251\355\225\264 \353\263\264\354\266\251\355\226\210\354\212\265\353\213\210\353\213\244."));
 return true;
}
bool AdvanceAction(RE::PlayerCharacter* actor,bool safe,Clock::time_point now){
 if(!action.active())return false;
 if(!safe){StopAction(true);return false;}
 const auto ms=Millis(now);
 if(action.audioDue(ms)){
  action.markAudio(ms);PlayActionSound(actor,action.action);
 }
 if(!action.ready(ms))return false;
 const auto cue=action.action;
 // The scene overlay expires independently. Never rebuild player 3D at the light cue.
 StopAction(false);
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
 auto* clone=IsHeldKind(kind)?FindHeldClone(actor,Form<RE::TESObjectARMO>(PresentationArmor(kind)),
  Form<RE::TESObjectARMA>(PresentationAddon(kind))):nullptr;
 const auto socket=RigidHeldDisplay::InUse(rigidStatus.load())&&clone?rigidDisplay.LightSocket(clone):RigidHeldDisplay::VisualSocket{};
 nativeLightActive=nativeLight.Sync(actor,snapshot.lit&&kind>=0,snapshot.config.position,kind,
    ComputeLightSettings(snapshot.config,snapshot.fuel),clone,{socket.bone,socket.center});
}
void UpdateEmbeddedFlame(RE::PlayerCharacter* actor,int kind,bool lit,Clock::time_point now){
 if(kind==lastFlameKind&&lit==lastFlameLit&&now<flameNextCheck)return;
 lastFlameKind=kind;lastFlameLit=lit;flameNextCheck=now+std::chrono::milliseconds(260);
 if(IsHeldKind(kind)&&actor){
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
 if(!IsHeldKind(kind)&&actor){
  // Even if left-rig validation rejects the held item, its installed
  // ON variant must remain culled while the waist representation wins.
  for(int h=kLanternKinds;h<2*kLanternKinds;++h){
   auto* a=Form<RE::TESObjectARMO>(PresentationArmor(h));
   if(a&&actor->GetWornArmor(a->GetFormID())==a)
    SyncEmbeddedFlame(actor,h,false,a,Form<RE::TESObjectARMA>(PresentationAddon(h)));
  }
 }
 auto* armor=ValidPresentation(kind)?Form<RE::TESObjectARMO>(PresentationArmor(kind)):nullptr;
 auto* addon=ValidPresentation(kind)?Form<RE::TESObjectARMA>(PresentationAddon(kind)):nullptr;
 if(IsHeldKind(kind)){
  auto* clone=FindHeldClone(actor,armor,addon);
  lit=lit&&IsVerifiedLeftMount(FindFlameMount(clone,kind).bone);
 }
 const auto result=SyncEmbeddedFlame(actor,kind,lit,armor,addon);
 flameStatus=kind<0?FlameStatus::NoLantern:
  !result.selected?(result.oldMeshes?FlameStatus::OldMesh:FlameStatus::Missing):
  !lit?FlameStatus::Hidden:result.revealed?FlameStatus::Shown:FlameStatus::Blocked;
}
const char* EmbeddedFlameStatus(){
 switch(flameStatus.load()){
 case FlameStatus::Missing:return Localize("DWL flame: 0.5.6 mesh not found on worn lantern.","DWL \353\266\210\352\275\203: \354\236\245\354\260\251\355\225\234 \353\236\234\355\204\264\354\227\220\354\204\234 \355\230\270\355\231\230 \353\251\224\354\213\234\353\245\274 \354\260\276\354\247\200 \353\252\273\355\226\210\354\212\265\353\213\210\353\213\244.");
 case FlameStatus::OldMesh:return Localize("DWL flame: older mesh is overriding this version.","DWL \353\266\210\352\275\203: \354\235\264\354\240\204 \353\251\224\354\213\234\352\260\200 \354\235\264 \353\262\204\354\240\204\354\235\204 \353\215\256\354\226\264\354\223\260\352\263\240 \354\236\210\354\212\265\353\213\210\353\213\244.");
 case FlameStatus::Hidden:return Localize("DWL flame: 0.5.6 mesh found, switched OFF.","DWL \353\266\210\352\275\203: \355\230\270\355\231\230 \353\251\224\354\213\234\353\245\274 \354\260\276\354\225\230\354\212\265\353\213\210\353\213\244. \354\206\214\353\223\261 \354\203\201\355\203\234\354\236\205\353\213\210\353\213\244.");
 case FlameStatus::Shown:return Localize("DWL flame: 0.5.6 mesh found, switched ON.","DWL \353\266\210\352\275\203: \355\230\270\355\231\230 \353\251\224\354\213\234\353\245\274 \354\260\276\354\225\230\354\212\265\353\213\210\353\213\244. \354\240\220\353\223\261 \354\203\201\355\203\234\354\236\205\353\213\210\353\213\244.");
 case FlameStatus::Blocked:return Localize("DWL flame: 0.5.6 mesh found, visibility blocked.","DWL \353\266\210\352\275\203: \355\230\270\355\231\230 \353\251\224\354\213\234\353\245\274 \354\260\276\354\225\230\354\247\200\353\247\214 \353\266\210\352\275\203\354\235\264 \355\221\234\354\213\234\353\220\230\354\247\200 \354\225\212\354\212\265\353\213\210\353\213\244.");
 default:return Localize("DWL flame: no lantern equipped.","DWL \353\266\210\352\275\203: \354\236\245\354\260\251\355\225\234 \353\236\234\355\204\264\354\235\264 \354\227\206\354\212\265\353\213\210\353\213\244.");
 }
}
void PreviewMount(RE::PlayerCharacter* p,Clock::time_point now){
 if(!SafeModelRefresh(p)||livearm::Active()||action.active()){
  if(pending.load()||needsRefresh.load())mountFeedback=Paused()?MountFeedback::Paused:MountFeedback::Unsafe;
  return;
 }
 if(pending.load()||needsRefresh.load())Apply();
 if(!SafeModelRefresh(p))return;
 const int kind=WornLantern(p);
 bool lit;{std::scoped_lock g(lock);lit=kind>=0&&state.lit;}
 UpdateEmbeddedFlame(p,kind,lit,now);
 SyncLight(p,kind);
}
std::atomic_bool cameraTraceRequested{false};
std::ofstream cameraTrace;
Clock::time_point cameraTraceStart{},cameraTraceNext{};
RE::NiAVObject* priorTracedClone{}; // compare identity only; never dereference a previous object
unsigned traceCloneEpoch{};
template<class Main>
auto TraceWorldCamera(){
 if constexpr(requires{ Main::WorldRootCamera(); })return Main::WorldRootCamera();
 else return static_cast<RE::NiCamera*>(nullptr);
}
template<class Camera>
int TraceFrustum(Camera* c,RE::NiAVObject* obj){
 if(!c||!obj)return -1;
 if constexpr(requires{ c->NodeInFrustum(obj); })return c->NodeInFrustum(obj)?1:0;
 return -1;
}
bool TraceUnder(const RE::NiAVObject* node,const RE::NiAVObject* root){
 if(!root)return false;
 for(unsigned i=0;node&&i<48;++i,node=node->parent)if(node==root)return true;
 return false;
}
void TraceCamera(RE::PlayerCharacter* actor,int kind,Clock::time_point now){
 if(cameraTraceRequested.exchange(false)){
  cameraTrace.close();cameraTrace.clear();
  if(auto folder=SKSE::log::log_directory()){
   cameraTrace.open(*folder/"DWL-camera.csv",std::ios::out|std::ios::trunc);
   if(cameraTrace){
    cameraTrace<<"ms,view,weapon_drawn,kind,held_equipped,held_clone,trace_kind,matched_clone,nonflame_shapes,culled_shapes,nearest_bound_center,nearest_bound_surface,clone_epoch,on_player_tree,clone_app_culled,ancestor_app_culled,clone_in_frustum,shapes_in_frustum,flame_skin,verified_left,grip_matches,grip_calls,grip_fits,crown_to_hand,paused,right_weapon_type,left_item_present,rigid_body_status\n";
    cameraTraceStart=now;cameraTraceNext={};priorTracedClone=nullptr;traceCloneEpoch=0;
    livearm::gripCalls=0;livearm::gripFits=0;livearm::traceGrip=true;
   }
  }
  if(!cameraTrace)Status(Localize("Camera trace could not be opened.","\354\271\264\353\251\224\353\235\274 \354\247\204\353\213\250 \355\214\214\354\235\274\354\235\204 \354\227\264 \354\210\230 \354\227\206\354\212\265\353\213\210\353\213\244."));
 }
 if(!cameraTrace.is_open()||now<cameraTraceNext)return;
 if(now-cameraTraceStart>=std::chrono::seconds(12)){
  cameraTrace.close();livearm::traceGrip=false;priorTracedClone=nullptr;Status(Localize("Camera trace saved: SKSE/DWL-camera.csv","\354\271\264\353\251\224\353\235\274 \354\247\204\353\213\250 \354\240\200\354\236\245: SKSE/DWL-camera.csv"));return;
 }
 cameraTraceNext=now+std::chrono::milliseconds(120);
 auto* camera=RE::PlayerCamera::GetSingleton();
 auto* root=camera?camera->cameraRoot.get():nullptr;
 if(!actor||!root)return;
 // If drawing a weapon changes the presentation, sample the exact held slot
 // even if gameplay fell back to a worn lantern. Never change actor alpha.
 int held=-1;
 RE::NiAVObject* heldClone=nullptr;
 for(int i=kLanternKinds;i<2*kLanternKinds;++i){
  auto* armor=Form<RE::TESObjectARMO>(PresentationArmor(i));
  if(!armor||actor->GetWornArmor(armor->GetFormID())!=armor)continue;
  held=i;
  heldClone=FindHeldClone(actor,armor,Form<RE::TESObjectARMA>(PresentationAddon(i)));
  break;
 }
 const int traceKind=held>=0?held:kind;
 auto* clone=held>=0?heldClone:(ValidPresentation(kind)?FindHeldClone(actor,Form<RE::TESObjectARMO>(PresentationArmor(kind)),
  Form<RE::TESObjectARMA>(PresentationAddon(kind))):nullptr);
 if(clone!=priorTracedClone){++traceCloneEpoch;priorTracedClone=clone;}
 auto* worldCam=TraceWorldCamera<RE::Main>();
 const int cloneFrustum=TraceFrustum(worldCam,clone);
 int shapeFrustum=worldCam?0:-1;
 bool frustumSupported=false;
 const auto eye=root->world.translate;
 float center=1e9f,surface=1e9f;
 int shapes=0,culled=0;
 const auto seek=[&](auto&& self,RE::NiAVObject* obj,bool hidden,unsigned depth)->void{
  if(!obj||depth>48)return;
  hidden|=obj->GetAppCulled();
  if(auto* n=obj->AsNode()){
   for(const auto& ch:n->GetChildren())self(self,ch.get(),hidden,depth+1);
   return;
  }
  const char* name=obj->name.c_str();
  if(!obj->AsGeometry()||!name||EmbeddedFlameKind(name)>=0)return;
  ++shapes;if(hidden)++culled;
  const int in=TraceFrustum(worldCam,obj);
  if(in>=0){frustumSupported=true;shapeFrustum+=in;}
  const auto b=obj->worldBound;
  const auto diff=b.center-eye;
  const float dist=std::sqrt(diff.x*diff.x+diff.y*diff.y+diff.z*diff.z);
  if(std::isfinite(dist)&&std::isfinite(b.radius)&&b.radius>=0.f){
   center=std::min(center,dist);surface=std::min(surface,dist-b.radius);
  }
 };
 bool parentHidden=false;
 if(clone){
  auto* par=clone->parent;
  for(unsigned i=0;par&&i<36;++i,par=par->parent)parentHidden|=par->GetAppCulled();
  seek(seek,clone,parentHidden,0);
 }
 const auto mount=FindFlameMount(heldClone,traceKind);
 float crownDistance=-1.f;
 bool gripSeen=false;
 auto* node=mount.bone;
 for(unsigned depth=0;depth<24&&node&&node->parent&&heldClone;++depth,node=node->parent){
  const char* label=node->name.c_str(),*p=node->parent->name.c_str();
  if(p&&std::string_view(p)=="SHIELD"&&label&&IsHeldGripName(label)){
   gripSeen=true;
   if(auto* actorRoot=actor->Get3D(false))if(auto* hand=actorRoot->GetObjectByName(RE::BSFixedString("NPC L Hand [LHnd]"))){
    const auto d=livearm::HeldVector(node->world*RE::NiPoint3{4,3.40f,2}-hand->world.translate);
    const float length=heldpose::Len(d);
    if(std::isfinite(length))crownDistance=length;
   }
   break;
  }
 }
 const auto* rightForm=actor->GetEquippedObject(false);
 const auto* rightWeapon=rightForm?rightForm->As<RE::TESObjectWEAP>():nullptr;
 const int rightType=rightWeapon?static_cast<int>(rightWeapon->GetWeaponType()):-1;
 const auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(now-cameraTraceStart).count();
 cameraTrace<<ms<<','<<(camera->IsInFirstPerson()?"first":"third_or_other")<<','<<(actor->IsWeaponDrawn()?1:0)
  <<','<<kind<<','<<(held>=0?1:0)<<','<<(heldClone?1:0)<<','<<traceKind<<','<<(clone?1:0)
  <<','<<shapes<<','<<culled<<','<<(center<1e8f?center:-999.f)<<','<<(surface<1e8f?surface:-999.f)
  <<','<<traceCloneEpoch<<','<<TraceUnder(clone,actor->Get3D(false))<<','<<(clone&&clone->GetAppCulled())<<','<<parentHidden
  <<','<<cloneFrustum<<','<<(frustumSupported?shapeFrustum:-1)<<','<<(mount.bone!=nullptr)<<','<<IsVerifiedLeftMount(mount.bone)<<','<<gripSeen
  <<','<<livearm::gripCalls.load()<<','<<livearm::gripFits.load()<<','<<crownDistance<<','<<Paused()<<','<<rightType<<','<<(actor->GetEquippedObject(true)!=nullptr)<<','<<static_cast<int>(rigidStatus.load())<<'\n';
 cameraTrace.flush();
}
void Tick(){
 FlushSettings();
 auto* p=RE::PlayerCharacter::GetSingleton();
 const auto now=Clock::now();
 const bool playable=p&&p->Get3D(false)&&!p->IsDead()&&!Paused()&&!menuOpen.load();
 const int kind=playable?WornLantern(p):-1;
 const bool worn=kind>=0;
 if(!playable){
  if(cameraTrace.is_open())TraceCamera(p,kind,now);
  if(action.active())StopAction(true);
  livearm::Cancel();livearm::SetHold(nullptr,false);deferredToggle=false;
  auto* ui=RE::UI::GetSingleton();
  if(!p||!p->Get3D(false)||p->IsDead()||!ui||ui->IsMenuOpen("Main Menu")||ui->IsMenuOpen("Loading Menu")){
   nativeLight.Clear();nativeLightActive=false;
   rigidDisplay.Reset();rigidStatus=RigidHeldDisplay::Status::Off;
  }else if(menuOpen.load()&&SafeModelRefresh(p)){
   // Also retry if the engine was briefly blocked or the worn 3D is rebuilding.
   PreviewMount(p,now);
  }else if(menuOpen.load()){
   if(pending.load()||needsRefresh.load())mountFeedback=Paused()?MountFeedback::Paused:MountFeedback::Unsafe;
   Session snapshot;{std::scoped_lock g(lock);snapshot=state;}
   if(nativeLight.IsRegistered())nativeLight.UpdateTuning(ComputeLightSettings(snapshot.config,snapshot.fuel));
  }
  std::scoped_lock g(lock);hudPlayable=false;lastTick=now;wasBurning=false;
  return;
 }
 const bool canChange=worn&&SafeRefresh(p);
 const int previous=lastLanternKind;
 const bool modelChanged=kind!=previous;
 const bool switched=kind>=0&&previous>=0&&modelChanged;
 const bool sameLanternTransfer=switched&&HeldFamily(kind)==HeldFamily(previous);
 const auto gearVerb=EquipmentGesture(previous,kind,equipObserved,equipmentDirty.exchange(false));
 equipObserved=true;
 if(modelChanged){
  mountAttemptKind=-1;
  const bool pendingToggle=kind>=0&&deferredToggle;
  if(action.active())StopAction(true);
  livearm::Cancel();
  deferredToggle=pendingToggle;
  DropGearGesture();
  if(gearVerb){
   const auto settle=std::chrono::milliseconds(*gearVerb==MotionVerb::Equip?160:90);
   gearGesture=GearGesture{*gearVerb,kind,IsHeldKind(kind)||(*gearVerb==MotionVerb::Unequip&&IsHeldKind(previous)),now+settle,now+std::chrono::milliseconds(1300)};
   gearPending=true;
  }
 }
 auto dt=std::chrono::duration_cast<std::chrono::milliseconds>(now-lastTick).count();
 if(lastTick==Clock::time_point{}||dt<0||dt>1500)dt=0;
 lastTick=now;
 bool empty=false, autoRefill=false, partial=false;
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
  partial=state.fuel<Capacity(state.config);
 }
 if(canChange){
  const bool manual=refillRequested.exchange(false);
  if((manual&&partial)||(empty&&autoRefill)){
   if(Refill(p,empty))empty=false;
  }
 } else if(!worn&&refillRequested.exchange(false))Status(Localize("Equip the DWL lantern first.","\353\250\274\354\240\200 DWL \353\236\234\355\204\264\354\235\204 \354\236\245\354\260\251\355\225\230\354\204\270\354\232\224."));
 if(empty){
  {std::scoped_lock g(lock);RevealHud(now);}
  Status(Localize("Lantern out of fuel.","\353\236\234\355\204\264 \352\270\260\353\246\204\354\235\264 \353\226\250\354\226\264\354\241\214\354\212\265\353\213\210\353\213\244."));
 }
 {std::scoped_lock g(lock);wasBurning=canChange&&state.lit;}
 if(empty&&action.action==ActionCue::Snuff)StopAction(true);
 const bool animSafe=AnimSafe(p);
 livearm::Maintain(p->Get3D(false),animSafe,now);
 const bool wristOnly=IsHeldKind(kind)&&!animSafe&&WristOnlyWhileDrawn(p);
 RE::NiNode* heldShield=nullptr;
 RE::NiNode* heldGrip=nullptr;
 RE::NiNode* heldSwing=nullptr;
 RE::NiAVObject* heldClone=nullptr;
 std::optional<RE::NiPoint3> heldFlame;
 if(IsHeldKind(kind)){
  heldClone=FindHeldClone(p,Form<RE::TESObjectARMO>(PresentationArmor(kind)),
    Form<RE::TESObjectARMA>(PresentationAddon(kind)));
  if(heldClone){
   const auto mount=FindFlameMount(heldClone,kind);
   if(IsVerifiedLeftMount(mount.bone)){
    heldSwing=mount.bone;
    heldFlame=mount.bone->world*mount.center;
    auto* n=mount.bone;
    for(unsigned depth=0;n&&depth<24;++depth,n=n->parent){
     const char* name=n->name.c_str();
     if(name&&IsHeldGripName(name))heldGrip=n;
     if(name&&std::string_view(name)=="SHIELD"){heldShield=n;break;}
    }
   }
  }
 }
 if(!heldShield||!heldGrip||heldGrip->parent!=heldShield)heldGrip=nullptr;
 livearm::SetHold(p->Get3D(false),IsHeldKind(kind)&&(animSafe||(wristOnly&&heldGrip)),heldShield,heldFlame?&*heldFlame:nullptr,wristOnly,heldGrip);
 AdvanceAction(p,canChange,now);
 lastLanternKind=kind;
 if(modelChanged||pending.load()||needsRefresh.load())Apply();
 bool visualLit;{std::scoped_lock g(lock);visualLit=worn&&state.lit;}
 UpdateEmbeddedFlame(p,kind,visualLit,now);
 bool rigidEnabled;{std::scoped_lock g(lock);rigidEnabled=state.config.rigidHeldBody;}
 const auto* camera=RE::PlayerCamera::GetSingleton();
 const auto* right=p->GetEquippedObject(false);
 const auto* weapon=right?right->As<RE::TESObjectWEAP>():nullptr;
 const bool bothHands=weapon&&(weapon->IsTwoHandedSword()||weapon->IsTwoHandedAxe()||weapon->IsBow()||weapon->IsCrossbow());
 rigidStatus=rigidDisplay.Sync(p->Get3D(false),heldClone,heldSwing,HeldFamily(kind),
  rigidEnabled&&IsHeldKind(kind)&&camera&&!camera->IsInFirstPerson()&&!bothHands&&!p->IsSwimming()&&!p->IsOnMount(),visualLit,now);
 SyncLight(p,kind);
 TraceCamera(p,kind,now);
 if(gearGesture){
  const auto cue=*gearGesture;
  if(now>=cue.expires||cue.kind!=kind)DropGearGesture();
  else if(now>=cue.earliest&&!livearm::Active()&&AnimSafe(p)&&!needsRefresh.load()){
   int position;{std::scoped_lock g(lock);position=state.config.position;}
   DropGearGesture();
   StartArmMotion(p,position,cue.verb,cue.held);
  }
 }
 if(deferredToggle&&canChange&&!action.active()&&!livearm::Active()&&!gearGesture){
  deferredToggle=false;RequestAction(p);
 }
}
VOID CALLBACK Timer(PVOID,BOOLEAN){
 if(!ready.load())return;
 const auto pulse=timerPulse.fetch_add(1);
 const bool active=RigidHeldDisplay::InUse(rigidStatus.load());
 const bool busy=actionPending.load()||livearm::Active()||equipmentDirty.load()||gearPending.load()||nativeLightActive.load();
 if(!active&&pulse%(busy?3u:15u)!=0)return;
 if(queued.exchange(true))return;
 const bool sample=active&&pulse%3u!=0&&!equipmentDirty.load();
 const auto token=generation.load();
 SKSE::GetTaskInterface()->AddTask([token,sample]{
  if(token==generation.load()&&ready.load()){
   if(sample&&RigidHeldDisplay::InUse(rigidStatus.load())&&!menuOpen.load()&&!Paused()){
    auto* actor=RE::PlayerCharacter::GetSingleton();
    auto* camera=RE::PlayerCamera::GetSingleton();
    if(!actor||!camera||camera->IsInFirstPerson()||!rigidDisplay.Sample(actor->Get3D(false)))Tick();
   }else Tick();
  }
  queued=false;
 });
}
void Queue(bool toggle=false,bool force=false){
 auto* tasks=SKSE::GetTaskInterface();if(!tasks)return;
 auto token=generation.load();
 tasks->AddTask([token,toggle,force](){
   if(token!=generation.load()||!ready.load())return;
   if(toggle){
     auto* p=RE::PlayerCharacter::GetSingleton();
     if(Paused()||menuOpen.load())return;
     if(WornLantern(p)<0){Status(Localize("Equip a DWL lantern first.","\353\250\274\354\240\200 DWL \353\236\234\355\204\264\354\235\204 \354\236\245\354\260\251\355\225\230\354\204\270\354\232\224."));return;}
     if(!SafeRefresh(p)){Status(Localize("Cannot toggle during combat, swimming, riding or unloaded 3D in this test.","\354\240\204\355\210\254\302\267\354\210\230\354\230\201\302\267\354\212\271\353\247\210 \354\244\221\354\235\264\352\261\260\353\202\230 \354\272\220\353\246\255\355\204\260 \353\252\250\353\215\270\354\235\204 \353\266\210\353\237\254\354\230\244\354\247\200 \353\252\273\355\225\234 \354\203\201\355\203\234\354\227\220\354\204\234\353\212\224 \354\274\234\352\261\260\353\202\230 \353\201\214 \354\210\230 \354\227\206\354\212\265\353\213\210\353\213\244."));return;}
     RequestAction(p);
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
 int key=-1;bool consumed;
 {
  std::scoped_lock g(lock);
  consumed=capture.Feed(static_cast<int>(b->GetIDCode()),b->IsDown(),b->GetDevice()==RE::INPUT_DEVICE::kKeyboard);
  if(consumed)key=capture.Take();
 }
 if(key>=2){
  Settings cfg;{std::scoped_lock g(lock);cfg=state.config;}
  cfg.hotkey=key;ChangeConfig(cfg);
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
   int key;{std::scoped_lock g(lock);key=state.config.hotkey;}
   bool toggle=false, pressed=false;
   for(auto* e=*events;e;e=e->next){auto* b=e->AsButtonEvent();if(!b||!b->IsDown())continue;pressed=true;if(b->GetDevice()==RE::INPUT_DEVICE::kKeyboard&&static_cast<int>(b->GetIDCode())==key){toggle=true;break;}}
   if(toggle)Queue(true);else if(pressed&&pending.load())Queue();
   return RE::BSEventNotifyControl::kContinue;
 }
};
InputSink sink;
void __stdcall OnMenu(SKSEMenuFramework::Model::EventType e){
 if(e==SKSEMenuFramework::Model::kOpenMenu)menuOpen=true;
 if(e==SKSEMenuFramework::Model::kCloseMenu){
  menuOpen=false;previewHud=false;{std::scoped_lock g(lock);capture.Cancel();}
  FlushSettings(true);if(pending.load())Queue();
 }
}
void __stdcall Render(){
 using namespace ImGuiMCP;
 Session active;std::string info;bool armed,writeFailed;
 {std::scoped_lock g(lock);active=state;info=status;armed=capture.armed;writeFailed=settingsWriteFailed;}
 Settings draft=active.config;
 TextUnformatted(Localize("Seven wearable lanterns / three mount presets / shared fuel tank","\353\236\234\355\204\264 7\354\242\205 / \354\236\245\354\260\251 \354\234\204\354\271\230 3\352\263\263 / \354\227\260\353\243\214 \352\263\265\354\234\240"));
 if(Button(Localize("Back Right###dwl_control_1","\353\222\244 \354\230\244\353\245\270\354\252\275###dwl_control_1")))draft.position=0;
 SameLine();if(Button(Localize("Front Right###dwl_control_2","\354\225\236 \354\230\244\353\245\270\354\252\275###dwl_control_2")))draft.position=1;
 SameLine();if(Button(Localize("Front Left###dwl_control_3","\354\225\236 \354\231\274\354\252\275###dwl_control_3")))draft.position=2;
 const char* positions[]={Localize("Back Right","\353\222\244 \354\230\244\353\245\270\354\252\275"),Localize("Front Right","\354\225\236 \354\230\244\353\245\270\354\252\275"),Localize("Front Left","\354\225\236 \354\231\274\354\252\275")};
 TextUnformatted(positions[Normalize(draft).position]);
 const auto keyText=std::string(Localize("Current toggle key: ","\355\230\204\354\236\254 \354\240\220\353\223\261\302\267\354\206\214\353\223\261 \355\202\244: "))+KeyLabel(active.config.hotkey);
 TextUnformatted(keyText.c_str());
 if((frameworkInput.load()||sinkReady.load())&&menuOpen.load()&&Button(armed?Localize("Restart key capture###dwl_key_capture","\355\202\244 \354\236\205\353\240\245 \353\213\244\354\213\234 \353\260\233\352\270\260###dwl_key_capture"):Localize("Rebind toggle key###dwl_key_capture","\354\240\220\353\223\261\302\267\354\206\214\353\223\261 \355\202\244 \353\263\200\352\262\275###dwl_key_capture"))){
  std::scoped_lock g(lock);capture.Begin();
 }
 if(armed){
  TextUnformatted(Localize("Press the new key. Escape cancels. Do not use the framework menu key.","\354\203\210 \355\202\244\353\245\274 \353\210\204\353\245\264\354\204\270\354\232\224. Esc\353\241\234 \354\267\250\354\206\214\355\225\240 \354\210\230 \354\236\210\354\212\265\353\213\210\353\213\244. \355\224\204\353\240\210\354\236\204\354\233\214\355\201\254 \353\251\224\353\211\264 \355\202\244\353\212\224 \354\247\200\354\240\225\355\225\230\354\247\200 \353\247\210\354\204\270\354\232\224."));
  if(Button(Localize("Cancel capture###dwl_control_4","\355\202\244 \354\247\200\354\240\225 \354\267\250\354\206\214###dwl_control_4"))){std::scoped_lock g(lock);capture.Cancel();}
 }
 // Number input remains available even if an older SMF intercepts keyboard capture.
 int keyCode=draft.hotkey;
 if(InputInt(Localize("Toggle key (DX code / fallback)###dwl_control_5","\354\240\220\353\223\261\302\267\354\206\214\353\223\261 \355\202\244 (\353\214\200\354\262\264 DX \354\275\224\353\223\234)###dwl_control_5"),&keyCode,0,0,ImGuiInputTextFlags_EnterReturnsTrue)&&keyCode>=2&&keyCode<=255)draft.hotkey=keyCode;
 SliderInt(Localize("Burn time per oil (minutes)###dwl_control_6","\352\270\260\353\246\204 1\352\260\234 \354\202\254\354\232\251 \354\213\234\352\260\204 (\353\266\204)###dwl_control_6"),&draft.burnMinutes,1,180);
 Checkbox(Localize("Automatically refill when empty###dwl_control_7","\352\270\260\353\246\204\354\235\264 \353\226\250\354\226\264\354\247\200\353\251\264 \354\236\220\353\217\231 \353\263\264\354\266\251###dwl_control_7"),&draft.autoRefill);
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
 const char* skins[]={Localize("Now using: Vanilla","\355\230\204\354\236\254 \354\212\244\355\203\200\354\235\274: \353\260\224\353\213\220\353\235\274"),Localize("Now using: Nordic","\355\230\204\354\236\254 \354\212\244\355\203\200\354\235\274: \353\205\270\353\245\264\353\224\225")};
 TextUnformatted(skins[Normalize(draft).hudStyle]);
 const bool sizeChanged=SliderInt(Localize("HUD size###dwl_control_20","HUD \355\201\254\352\270\260###dwl_control_20"),&draft.hudScale,25,200,"%d%%");
 const bool lengthChanged=SliderInt(Localize("HUD gauge length###dwl_control_21","HUD \352\262\214\354\235\264\354\247\200 \352\270\270\354\235\264###dwl_control_21"),&draft.hudLength,30,250,"%d%%");
 const bool heightChanged=SliderInt(Localize("HUD gauge height###dwl_control_22","HUD \352\262\214\354\235\264\354\247\200 \353\206\222\354\235\264###dwl_control_22"),&draft.hudHeight,25,300,"%d%%");
 if(Button(Localize("Reset gauge dimensions###dwl_control_23","\352\262\214\354\235\264\354\247\200 \355\201\254\352\270\260 \354\264\210\352\270\260\355\231\224###dwl_control_23"))){draft.hudLength=100;draft.hudHeight=100;previewHud=true;}
 const bool textChanged=Checkbox(Localize("Show HUD text (title / ON / OFF)###dwl_control_24","HUD \352\270\200\354\236\220 \355\221\234\354\213\234 (\354\235\264\353\246\204 / \354\240\220\353\223\261\302\267\354\206\214\353\223\261)###dwl_control_24"),&draft.hudLabel);
 const bool valueChanged=Checkbox(Localize("Show fuel percentage###dwl_control_25","\353\202\250\354\235\200 \352\270\260\353\246\204\353\237\211 % \355\221\234\354\213\234###dwl_control_25"),&draft.hudPercent);
 if(sizeChanged||lengthChanged||heightChanged||textChanged||valueChanged)previewHud=true;
 Checkbox(Localize("Independent 3P hand lantern body###dwl_control_26","3\354\235\270\354\271\255 \354\206\220 \353\236\234\355\204\264 \353\263\270\354\262\264 \353\263\204\353\217\204 \355\221\234\354\213\234###dwl_control_26"),&draft.rigidHeldBody);
 const char* bodyStates[]={Localize("Original equipment renderer","\352\270\260\353\263\270 \354\236\245\353\271\204 \355\221\234\354\213\234 \353\260\251\354\213\235"),Localize("Waiting for verified held rig","\354\206\220 \353\236\234\355\204\264 \353\252\250\353\215\270 \355\231\225\354\235\270 \354\244\221"),Localize("Independent hand lantern renderer: compatibility mode","\354\206\220 \353\236\234\355\204\264 \353\263\204\353\217\204 \355\221\234\354\213\234: \355\230\270\355\231\230 \353\252\250\353\223\234"),Localize("Original renderer fallback","\352\270\260\353\263\270 \355\221\234\354\213\234 \353\260\251\354\213\235\354\234\274\353\241\234 \354\240\204\355\231\230"),Localize("Independent hand lantern renderer: live HDT-SMP","\354\206\220 \353\236\234\355\204\264 \353\263\204\353\217\204 \355\221\234\354\213\234: \354\213\244\354\213\234\352\260\204 HDT-SMP")};
 TextUnformatted(bodyStates[static_cast<unsigned>(rigidStatus.load())]);
 if(Button(Localize("Record 12s camera trace###dwl_control_27","12\354\264\210 \354\271\264\353\251\224\353\235\274 \354\247\204\353\213\250 \352\270\260\353\241\235###dwl_control_27"))){cameraTraceRequested=true;Status(Localize("Close menu and zoom now. Trace: SKSE/DWL-camera.csv","\353\251\224\353\211\264\353\245\274 \353\213\253\352\263\240 \354\213\234\354\240\220\354\235\204 \355\231\225\353\214\200\355\225\230\352\261\260\353\202\230 \354\266\225\354\206\214\355\225\230\354\204\270\354\232\224. \352\270\260\353\241\235: SKSE/DWL-camera.csv"));}
 if(Button(Localize("Refill with one Lantern Oil###dwl_control_28","\353\236\234\355\204\264 \352\270\260\353\246\204 1\352\260\234\353\241\234 \353\263\264\354\266\251###dwl_control_28"))){refillRequested=true;Status(Localize("Close the menu to refill.","\353\251\224\353\211\264\353\245\274 \353\213\253\354\234\274\353\251\264 \352\270\260\353\246\204\354\235\204 \353\263\264\354\266\251\355\225\251\353\213\210\353\213\244."));}
 if(Button(Localize("Restore defaults###dwl_control_29","\352\270\260\353\263\270\352\260\222\354\234\274\353\241\234 \353\220\230\353\217\214\353\246\254\352\270\260###dwl_control_29")))draft=Settings{};
 if(draft!=active.config)ChangeConfig(draft);
 FlushSettings();
 if(writeFailed)TextUnformatted(Localize("INI write failed; settings still apply to this game session.","INI \355\214\214\354\235\274\354\227\220 \354\240\200\354\236\245\355\225\230\354\247\200 \353\252\273\355\226\210\354\212\265\353\213\210\353\213\244. \354\247\200\352\270\210 \354\213\244\355\226\211 \354\244\221\354\235\270 \352\262\214\354\236\204\354\227\220\353\212\224 \354\204\244\354\240\225\354\235\264 \354\240\201\354\232\251\353\220\251\353\213\210\353\213\244."));
 else TextUnformatted(Localize("Changes save automatically. Position previews live when safe.","\353\263\200\352\262\275 \354\202\254\355\225\255\354\235\200 \354\236\220\353\217\231 \354\240\200\354\236\245\355\225\251\353\213\210\353\213\244. \353\263\200\352\262\275 \352\260\200\353\212\245\355\225\234 \354\203\201\355\203\234\354\227\220\354\204\234\353\212\224 \354\236\245\354\260\251 \354\234\204\354\271\230\353\245\274 \353\260\224\353\241\234 \353\257\270\353\246\254 \353\263\274 \354\210\230 \354\236\210\354\226\264\354\232\224."));
 TextUnformatted(MountFeedbackText());
 Separator();
 TextUnformatted(active.lit?Localize("Requested state: ON","\354\232\224\354\262\255 \354\203\201\355\203\234: \354\240\220\353\223\261"):Localize("Requested state: OFF","\354\232\224\354\262\255 \354\203\201\355\203\234: \354\206\214\353\223\261"));
 TextUnformatted(info.c_str());
 char meter[16];std::snprintf(meter,sizeof(meter),"%u%%",FuelPercent(active.fuel,active.config));
 ProgressBar(static_cast<float>(active.fuel)/Capacity(active.config),ImVec2(180,0),meter);
 TextUnformatted(Localize("Buy Lantern Oil at general-goods stores or craft it at a forge.","\353\236\234\355\204\264 \352\270\260\353\246\204\354\235\200 \354\236\241\355\231\224\354\240\220\354\227\220\354\204\234 \354\202\254\352\261\260\353\202\230 \353\214\200\354\236\245\352\260\204\354\227\220\354\204\234 \353\247\214\353\223\244 \354\210\230 \354\236\210\354\212\265\353\213\210\353\213\244."));
 if(Form<RE::TESObjectARMO>(kHeldArmorLocal))
  TextUnformatted(Localize("Buy or forge either lantern type. The hand lantern uses the left shield slot and shares fuel.","\353\221\220 \354\242\205\353\245\230 \353\252\250\353\221\220 \354\236\241\355\231\224\354\240\220\354\227\220\354\204\234 \354\202\254\352\261\260\353\202\230 \353\214\200\354\236\245\352\260\204\354\227\220\354\204\234 \353\247\214\353\223\244 \354\210\230 \354\236\210\354\212\265\353\213\210\353\213\244. \354\206\220 \353\236\234\355\204\264\354\235\200 \354\231\274\354\206\220 \353\260\251\355\214\250 \354\212\254\353\241\257\354\235\204 \354\223\260\353\251\260 \352\270\260\353\246\204\354\235\200 \352\263\265\354\234\240\355\225\251\353\213\210\353\213\244."));
 const auto merchantInfo=std::string(Localize("General merchant stock bases linked: ","\353\236\234\355\204\264 \354\236\254\352\263\240\352\260\200 \354\227\260\352\262\260\353\220\234 \354\236\241\355\231\224\354\203\201\354\235\270 \354\210\230: "))+std::to_string(stockedVendorBases.load());
 TextUnformatted(merchantInfo.c_str());
 TextUnformatted(livearm::installed?Localize("One-arm motion: third-person idle, walk and run.","\355\225\234 \355\214\224 \353\252\250\354\205\230: 3\354\235\270\354\271\255 \353\214\200\352\270\260\302\267\352\261\267\352\270\260\302\267\353\213\254\353\246\254\352\270\260\354\227\220 \354\240\201\354\232\251\353\220\251\353\213\210\353\213\244."):Localize("One-arm motion unavailable: sound and light still work.","\355\225\234 \355\214\224 \353\252\250\354\205\230\354\235\204 \354\223\270 \354\210\230 \354\227\206\354\212\265\353\213\210\353\213\244. \354\206\214\353\246\254\354\231\200 \353\266\210\353\271\233\354\235\200 \354\236\221\353\217\231\355\225\251\353\213\210\353\213\244."));
 TextUnformatted(nativeLightActive.load() ? Localize("DWL native light: registered","DWL \352\264\221\354\233\220: \355\231\234\354\204\261") : Localize("DWL native light: idle","DWL \352\264\221\354\233\220: \353\271\204\355\231\234\354\204\261"));
 TextUnformatted(EmbeddedFlameStatus());
 TextUnformatted(GetModuleHandleW(L"hdtSMP64.dll") ?
  Localize("HDT-SMP DLL loaded. DWL meshes have a ring-pivot rig.","HDT-SMP DLL\354\235\204 \353\266\210\353\237\254\354\231\224\354\212\265\353\213\210\353\213\244.") :
  Localize("HDT-SMP DLL not loaded. Install the Skyrim SE 1.5.97 build for swing.","HDT-SMP DLL\354\235\204 \353\266\210\353\237\254\354\230\244\354\247\200 \353\252\273\355\226\210\354\212\265\353\213\210\353\213\244. \355\235\224\353\223\244\353\246\274\354\235\204 \354\223\260\353\240\244\353\251\264 Skyrim SE 1.5.97\354\232\251 \353\271\214\353\223\234\353\245\274 \354\204\244\354\271\230\355\225\230\354\204\270\354\232\224."));
}
void __stdcall DrawHud(){
 using namespace ImGuiMCP;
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
 if(nordic)PaintNordicFuel(theme,BuildNordicMeter(theme,fraction),rect,cap,gradient);
 else PaintVanillaFuel(theme,fraction,rect,cap,gradient);
 const float x=nordic?7.f:10.f,y=2.f;
 PaintHudFlask(theme,x,y,view.lit,nordic,rect);
 const auto textIn=[&](ImVec2 lo,ImVec2 hi,const std::string& label,bool alignRight){
  if(label.empty()||hi.x<=lo.x||hi.y<=lo.y)return;
  ImVec2 at=lo;
  if(clip)ImDrawListManager::PushClipRect(draw,lo,hi,true);
  if(GetMenuFrameworkFunction<FARPROC>("ImDrawList_AddText_FontPtr")){
   float font=std::min(13.f*scale,hi.y-lo.y);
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
   if(font>=1.f)ImDrawListManager::AddText(draw,nullptr,font,at,color(theme.label),label.c_str(),nullptr,0.f,&fine);
  }else if(clip&&scale>=.85f){
   if(alignRight)if(auto measure=GetMenuFrameworkFunction<void(*)(ImVec2*,const char*,const char*,bool,float)>("igCalcTextSize")){
    ImVec2 extent{};measure(&extent,label.c_str(),nullptr,false,0.f);
    at.x=std::max(lo.x,hi.x-extent.x);
   }
   ImDrawListManager::AddText(draw,at,color(theme.label),label.c_str());
  }
  if(clip)ImDrawListManager::PopClipRect(draw);
 };
 const auto title=HudReadout(view.config.hudLabel,false,theme,view.lit,0);
 const float titleRight=view.config.hudPercent?std::min(w-3.f,number.x-3.f):w-3.f;
 textIn(xy(x+(nordic?20.f:13.f),y),xy(titleRight,headerBottom),title,false);
 if(view.config.hudPercent){
  const auto fuel=HudReadout(false,true,theme,view.lit,FuelPercent(view.fuel,view.config));
  textIn(xy(number.x,number.y),xy(number.right,number.bottom),fuel,true);
 }
}

void RegisterMenu(){
 if(!SKSEMenuFramework::IsInstalled()||!GetMenuFrameworkModule())return;
 if(!GetMenuFrameworkFunction<SKSEMenuFramework::Model::RegisterEventFuction>("RegisterEventPriority")||!GetMenuFrameworkFunction<SKSEMenuFramework::Model::AddSectionItemFunction>("AddSectionItem")){Status(Localize("Unsupported Menu Framework API.","\354\247\200\354\233\220\353\220\230\354\247\200 \354\225\212\353\212\224 \353\251\224\353\211\264 \355\224\204\353\240\210\354\236\204\354\233\214\355\201\254 API\354\236\205\353\213\210\353\213\244."));return;}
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
 cameraTrace.close();cameraTraceRequested=false;livearm::traceGrip=false;priorTracedClone=nullptr;
 FlushSettings(true);lastEmptyNotification={};previewHud=false;livearm::SetHold(nullptr,false);
 StopAction(true);DropGearGesture();equipmentDirty=false;equipObserved=false;lastLanternKind=-1;lastFlameKind=-2;lastFlameLit=false;flameNextCheck={};flameStatus=FlameStatus::NoLantern;
 mountAttemptKind=mountAttemptPosition=-1;mountFeedback=MountFeedback::Unworn;
 ++generation;ready=false;menuOpen=false;pending=false;needsRefresh=false;refillRequested=false;
 nativeLight.Clear();nativeLightActive=false;rigidDisplay.Reset();rigidStatus=RigidHeldDisplay::Status::Off;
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
 ready=true;menuOpen=false;pending=true;needsRefresh=true;Queue(false,true);
}
void Save(SKSE::SerializationInterface* io){
 if(!ready.load())return;
 FlushSettings(true);
 std::scoped_lock g(lock);
 io->WriteRecord(kFuelRecord,1,SaveData{state.fuel,state.lit?1u:0u});
}
void Load(SKSE::SerializationInterface* io){
 std::scoped_lock g(lock);
 std::uint32_t type,version,len;
 while(io->GetNextRecordInfo(type,version,len)){
  if(type!=kFuelRecord||version!=1||len!=sizeof(SaveData))continue;
  SaveData data{};
  if(io->ReadRecordData(data)==sizeof(data)&&data.lit<=1)restore=data;
 }
}
void Message(SKSE::MessagingInterface::Message* m){if(!m)return;switch(m->type){
 case SKSE::MessagingInterface::kPostPostLoad:RegisterMenu();break;
 case SKSE::MessagingInterface::kInputLoaded:if(auto* input=RE::BSInputDeviceManager::GetSingleton();input&&!sinkReady.exchange(true))input->AddEventSink(&sink);break;
 case SKSE::MessagingInterface::kDataLoaded:
  livearm::Install();
  if(auto* events=RE::ScriptEventSourceHolder::GetSingleton())events->AddEventSink(&equipListener);
  stockedVendorBases=InstallMerchantOil(plugin);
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
SKSEPluginLoad(const SKSE::LoadInterface* skse){
 if(skse->RuntimeVersion()!=REL::Version{1,5,97,0})return false;
 SKSE::Init(skse);ini=std::filesystem::absolute(L"Data/SKSE/Plugins/DWL.ini").wstring();
 const auto languageIni=std::filesystem::path(ini).parent_path()/L"DWL_Language.ini";
 koreanUi=GetPrivateProfileIntW(L"DWL",L"Korean",0,languageIni.c_str())==1;
 status=Localize("Load a game first.","\353\250\274\354\240\200 \352\262\214\354\236\204\354\235\204 \353\266\210\353\237\254\354\230\244\354\204\270\354\232\224.");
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
