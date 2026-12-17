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
#include "HeldVisibility.h"
#include "MerchantStock.h"
#include "NativeLanternLight.h"

#include "MountPlacement.h"
#include "EmbeddedFlame.h"
#include "HeldLantern.h"
#include "SKSEMenuFramework.h"

namespace {
using namespace dwl;
constexpr auto plugin="DynamicWearableLantern.esp";
constexpr RE::FormID oilLocal=0x80C, igniteSoundLocal=0x80E, snuffSoundLocal=0x80F;
int lastLanternKind=-1;

std::mutex lock,settingsIO;
Session state;
customhud::Skin customSkin;
std::atomic_int sampleMode{0};
NativeLanternLight nativeLight;

std::atomic_bool nativeLightActive{false}, frameworkInput{false}, previewHud{false};

Capture capture;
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
std::optional<GearGesture> gearGesture;
bool deferredToggle=false;
BeltDelay beltDelay;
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

Settings ReadSettings(){
 auto get=[](const wchar_t* k,int d){return static_cast<int>(GetPrivateProfileIntW(L"Runtime",k,GetPrivateProfileIntW(L"DWL",k,d,ini.c_str()),ini.c_str()));};
 return Normalize({get(L"Position",0),get(L"Hotkey",38),get(L"BurnMinutes",30),get(L"AutoRefill",1)!=0,get(L"HudMode",1),get(L"HudSeconds",5),get(L"HudX",1),get(L"HudY",94),get(L"LightRadius",380),get(L"LightBrightness",135),get(L"HudStyle",VanillaHud),get(L"HudScale",100),get(L"HudLabel",1)!=0,get(L"HudPercent",1)!=0,get(L"HudLength",100),get(L"HudHeight",100)});
}
bool WriteSettings(Settings s){
 std::wstring section;
 auto put=[&](const wchar_t* k,int value){section+=k;section+=L'=';section+=std::to_wstring(value);section.push_back(L'\0');};
 put(L"Position",s.position);put(L"Hotkey",s.hotkey);put(L"BurnMinutes",s.burnMinutes);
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
 if(livearm::Active()||action.active()||(worn>=0&&!SafeModelRefresh(p))){pending=true;return;}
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
 auto* armor=Form<RE::TESObjectARMO>(lanternFamilies[worn].armor);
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
ArmAccess ArmAccessFor(RE::PlayerCharacter* actor){
 if(menuOpen.load()||!SafeModelRefresh(actor))return {};
 auto* camera=RE::PlayerCamera::GetSingleton();
 if(!camera||camera->IsInFirstPerson())return {};
 const auto state=actor->GetWeaponState();
 const auto& flags=actor->actorState2;
 const bool busy=actor->GetAttackState()!=RE::ATTACK_STATE_ENUM::kNone||
                 flags.wantBlocking||flags.staggered||flags.recoil;
 return ArmWindow(state,camera->IsInThirdPerson(),busy);
}
// Tick has already checked playable state, the player model and menus.
carry::HeldView HeldViewFor(RE::PlayerCharacter* actor){
 if(actor->IsOnMount()||actor->IsSwimming())return {};
 auto* camera=RE::PlayerCamera::GetSingleton();
 if(!camera||!camera->IsInThirdPerson())return {};
 if(!actor->IsWeaponDrawn())return {true,false,false};
 auto* right=actor->GetEquippedObject(false);
 const auto* w=right?right->As<RE::TESObjectWEAP>():nullptr;
 const bool twoHanded=w&&(w->IsTwoHandedSword()||w->IsTwoHandedAxe()||w->IsBow()||w->IsCrossbow());
 return {true,true,twoHanded};
}
bool StartArmMotion(RE::PlayerCharacter* actor,int position,MotionVerb verb,bool held=false){
 const bool carries=held||IsHeldKind(WornLantern(actor));
 const bool lightCue=verb==MotionVerb::Ignite||verb==MotionVerb::Snuff;
 const int pose=carries?(lightCue?kHeldActionPosition:kHeldArmPosition):position;
 return ArmAccessFor(actor).Allows(pose)&&livearm::Begin(actor->Get3D(false),pose,verb,Clock::now());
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
 const bool combat=mode==SwitchMode::Combat;
 if(combat){beltDelay={};deferredToggle=false;}
 if(kind!=lastLanternKind||(!combat&&(livearm::Active()||gearGesture.has_value()))){deferredToggle=true;return;}
 if(!combat&&beltDelay.Wait(ValidLanternKind(kind)&&ArmAccessFor(actor).transition,Clock::now())){
  deferredToggle=true;return;
 }
 bool lit,empty,autoRefill;int position;
 {std::scoped_lock g(lock);lit=state.lit;empty=!state.fuel;autoRefill=state.config.autoRefill;position=state.config.position;}
 if(!lit&&empty&&!autoRefill){NotifyEmptyFuel();return;}
 if(!lit&&empty){
  auto* data=RE::TESDataHandler::GetSingleton();
  auto* oil=data?data->LookupForm<RE::TESObjectMISC>(oilLocal,plugin):nullptr;
  if(!oil){return;}
  const auto inventory=actor->GetInventoryCounts([&](RE::TESBoundObject& item){return &item==oil;});
  const auto it=inventory.find(oil);
  if(it==inventory.end()||it->second<=0){NotifyEmptyFuel();return;}
 }
 const auto cue=lit?ActionCue::Snuff:ActionCue::Ignite;
 action.begin(cue,Millis(Clock::now()),mode);actionPending=true;
 action.waitForMarker=!combat&&StartArmMotion(actor,position,lit?MotionVerb::Snuff:MotionVerb::Ignite);
 action.marker=action.waitForMarker; // Native gesture uses the same steady clock as the sound/light cue.
 if(!action.waitForMarker){
  action.markAudio(Millis(Clock::now()));PlayActionSound(actor,cue);
 }
}
bool Refill(RE::PlayerCharacter* p, bool relight){
 if(!ConsumeOil(p)){return false;}
 {std::scoped_lock g(lock);state.Refill();if(relight)state.lit=true;RevealHud(Clock::now());}
 
 return true;
}
bool AdvanceAction(RE::PlayerCharacter* actor,SwitchMode mode,Clock::time_point now){
 if(!action.active())return false;
 if(mode==SwitchMode::Blocked){StopAction(true);return false;}
 // Combat can start during a reach. Finish the cue even though the
 // animation has been cancelled, without playing the sound twice.
 action.updateMode(mode);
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

 nativeLightActive=nativeLight.Sync(actor,snapshot.lit&&kind>=0,snapshot.config.position,kind,
    ComputeLightSettings(snapshot.config,snapshot.fuel),clone);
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
 SyncEmbeddedFlame(actor,kind,lit,armor,addon);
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
std::atomic_bool hudScreenClear{false};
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
 const int kind=playable?WornLantern(p):-1;
 const bool worn=kind>=0;
 if(!playable){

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
 const auto gearVerb=EquipmentGesture(previous,kind,equipObserved,equipmentDirty.exchange(false));
 equipObserved=true;
 if(modelChanged){
  mountAttemptKind=-1;
  const bool pendingToggle=kind>=0&&deferredToggle&&beltDelay.until==Clock::time_point{};
  beltDelay={};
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
 }else if(!worn)refillRequested=false;
 if(empty){
  {std::scoped_lock g(lock);RevealHud(now);}
  
 }
 {std::scoped_lock g(lock);wasBurning=canChange&&state.lit;}
 if(empty&&action.action==ActionCue::Snuff)StopAction(true);
 const auto access=ArmAccessFor(p);
 if(!canChange&&beltDelay.until!=Clock::time_point{}){deferredToggle=false;beltDelay={};}
 livearm::Maintain(p->Get3D(false),access,now);
 if(mode==SwitchMode::Combat){
  DropGearGesture();
  beltDelay={};
 }
 const auto heldView=IsHeldKind(kind)?HeldViewFor(p):carry::HeldView{};
 const bool wristOnly=!access.held&&heldView.WristOnly();
 RE::NiNode* heldParent=nullptr;
 RE::NiNode* heldGrip=nullptr;

 RE::NiAVObject* heldClone=nullptr;
 std::optional<RE::NiPoint3> heldFlame;
 if(IsHeldKind(kind)){
  heldClone=FindHeldClone(p,Form<RE::TESObjectARMO>(PresentationArmor(kind)),
    Form<RE::TESObjectARMA>(PresentationAddon(kind)));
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
 livearm::SetHold(p->Get3D(false),IsHeldKind(kind)&&(access.held||(wristOnly&&heldGrip)),heldParent,heldFlame?&*heldFlame:nullptr,wristOnly,heldGrip);
 AdvanceAction(p,mode,now);
 lastLanternKind=kind;
 if(modelChanged||pending.load()||needsRefresh.load())Apply();
 bool visualLit;{std::scoped_lock g(lock);visualLit=worn&&state.lit;}
 UpdateEmbeddedFlame(p,kind,visualLit,now);

SyncLight(p,kind);

 if(gearGesture){
  const auto cue=*gearGesture;
  if(now>=cue.expires||cue.kind!=kind)DropGearGesture();
  else if(now>=cue.earliest&&!livearm::Active()&&(cue.held?access.held:access.belt)&&!needsRefresh.load()){
   int position;{std::scoped_lock g(lock);position=state.config.position;}
   DropGearGesture();
   StartArmMotion(p,position,cue.verb,cue.held);
  }
 }
 if(deferredToggle&&canChange&&!action.active()&&!livearm::Active()&&!gearGesture){
  deferredToggle=false;RequestAction(p,kind,mode);
 }
}
VOID CALLBACK Timer(PVOID,BOOLEAN){
 if(!ready.load())return;
 const auto pulse=timerPulse.fetch_add(1);

 const bool busy=actionPending.load()||livearm::Active()||equipmentDirty.load()||gearPending.load()||nativeLightActive.load();
 if(pulse%(busy?3u:15u)!=0)return;
 if(queued.exchange(true))return;

 const auto token=generation.load();
 SKSE::GetTaskInterface()->AddTask([token]{
  if(token==generation.load()&&ready.load())Tick();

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
     if(!Playable(p))return;
     const int kind=WornLantern(p);
     RequestAction(p,kind,SwitchFor(p,kind));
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
  menuOpen=false;previewHud=false;sampleMode=0;{std::scoped_lock g(lock);capture.Cancel();}
  FlushSettings(true);if(pending.load())Queue();
 }
}
void __stdcall Render(){
 using namespace ImGuiMCP;
 Session active;bool armed,writeFailed;
 {std::scoped_lock g(lock);active=state;armed=capture.armed;writeFailed=settingsWriteFailed;}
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
