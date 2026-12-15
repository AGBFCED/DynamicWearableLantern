#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <Windows.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <cstdint>
#include <cstring>
#include "State.h"
#include "LanternCue.h"
#include "OarLanternMotion.h"
#include "MerchantStock.h"
#include "NativeLanternLight.h"
#include "SKSEMenuFramework.h"

namespace {
using namespace dwl;
constexpr auto plugin="DynamicWearableLantern.esp";
constexpr RE::FormID oilLocal=0x80C, igniteSoundLocal=0x80E, snuffSoundLocal=0x80F;
constexpr RE::FormID armors[]={0x801,0x813},addons[]={0x800,0x812};
int lastLanternKind=-1;
std::atomic_size_t stockedVendorBases{0};
std::mutex lock,settingsIO;
Session state;
NativeLanternLight nativeLight;
std::atomic_bool nativeLightActive{false}, frameworkInput{false}, previewHud{false};
Capture capture;
std::wstring ini;
std::atomic_bool ready{false}, menuOpen{false}, pending{false}, needsRefresh{false}, sinkReady{false};
std::atomic_uint64_t generation{0};
using Clock=std::chrono::steady_clock;
std::atomic_bool queued{false}, refillRequested{false}, actionPending{false}, actionMarker{false};
std::atomic<ActionCue> expectedMarker{ActionCue::None};
std::atomic_bool oarMotionActive{false},oarIdleEnded{false};
Clock::time_point oarStarted{},oarDeadline{},equipCueUntil{};
bool deferredToggle=false;
std::atomic_uint timerPulse{0};
LanternCue action;
RE::BSSoundHandle playingSound;
bool equipObserved=false;
HANDLE tickTimer=nullptr;
Clock::time_point settingsDue{};
std::uint64_t configRevision=0;
bool settingsDirty=false,settingsWriteFailed=false;
Clock::time_point lastTick{}, hudUntil{};  // lastTick is game-thread only; hudUntil protected by lock
bool wasBurning=false, equipped=false, hudPlayable=false;
struct SaveData { std::uint32_t fuel; std::uint32_t lit; };
static_assert(sizeof(SaveData)==8);
std::optional<SaveData> restore;
constexpr std::uint32_t kSerializationID=0x314C5744u, kFuelRecord=0x4C455546u;
std::string status="Load a game first.";
void Status(std::string s){std::scoped_lock g(lock);status=std::move(s);}
Settings ReadSettings(){
 auto get=[](const wchar_t* k,int d){return static_cast<int>(GetPrivateProfileIntW(L"Runtime",k,GetPrivateProfileIntW(L"DWL",k,d,ini.c_str()),ini.c_str()));};
 return Normalize({get(L"Position",0),get(L"Hotkey",38),get(L"BurnMinutes",30),get(L"AutoRefill",1)!=0,get(L"HudMode",1),get(L"HudSeconds",5),get(L"HudX",1),get(L"HudY",94),get(L"LightRadius",380),get(L"LightBrightness",135)});
}
bool WriteSettings(Settings s){
 std::wstring section;
 auto put=[&](const wchar_t* k,int value){section+=k;section+=L'=';section+=std::to_wstring(value);section.push_back(L'\0');};
 put(L"Position",s.position);put(L"Hotkey",s.hotkey);put(L"BurnMinutes",s.burnMinutes);
 put(L"AutoRefill",s.autoRefill);put(L"HudMode",s.hudMode);put(L"HudSeconds",s.hudSeconds);put(L"HudX",s.hudX);put(L"HudY",s.hudY);put(L"LightRadius",s.lightRadius);put(L"LightBrightness",s.lightBrightness);section.push_back(L'\0');
 return WritePrivateProfileSectionW(L"Runtime",section.c_str(),ini.c_str())!=0;
}
void ChangeConfig(Settings draft){
 draft=Normalize(draft);
 std::scoped_lock g(lock);
 if(draft==state.config)return;
 if(draft.position!=state.config.position)pending=true;
 state.Change(draft);
 ++configRevision;settingsDirty=true;settingsDue=Clock::now()+std::chrono::milliseconds(360);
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
 for(int kind=0;kind<2;++kind){
  if(auto* armor=Form<RE::TESObjectARMO>(armors[kind]);armor&&player->GetWornArmor(armor->GetFormID())==armor)return kind;
 }
 return -1;
}
bool Paused(){auto* ui=RE::UI::GetSingleton();return !ui||ui->GameIsPaused()||ui->IsMenuOpen("Console")||ui->IsMenuOpen("Main Menu")||ui->IsMenuOpen("Loading Menu")||ui->IsMenuOpen("Dialogue Menu")||ui->IsMenuOpen("DialogueMenu");}
bool SafeRefresh(RE::PlayerCharacter* p){return p&&p->Get3D(false)&&!p->IsDead()&&!p->IsOnMount()&&!p->IsInCombat()&&!p->IsSwimming()&&!Paused()&&!menuOpen.load();}
// Only called on SKSE's game task queue. Do not hold engine pointers across tasks.
void Apply(bool force=false){
 if(!ready.load())return;
 auto* p=RE::PlayerCharacter::GetSingleton();
 const int worn=WornLantern(p);
 Session snapshot;{std::scoped_lock g(lock);snapshot=state;}
 bool changed=false, anyForm=false;
 for(int kind=0;kind<2;++kind){
  auto* aa=Form<RE::TESObjectARMA>(addons[kind]);if(!aa)continue;
  anyForm=true;
  // Keep the same live armor model through ignition/snuff. Rebuilding the
  // actor's 3D to swap meshes interrupts the arm graph right at the cue.
  const auto path=WornModelPath(kind,snapshot.config.position,worn);
  for(auto& model:aa->bipedModels){
   const auto* old=model.GetModel();
   if(!old||std::strcmp(old,path)!=0){model.SetModel(path);if(kind==worn)changed=true;}
  }
 }
 if(!anyForm){Status("DWL ESP / forms missing. Check mod installation.");pending=false;needsRefresh=false;return;}
 if(changed||force)needsRefresh=true;
 pending=false;
 if(worn<0){needsRefresh=false;return;}
 if(needsRefresh.load()){
   if(!SafeRefresh(p)||oarMotionActive.load()){pending=true;return;}
   // Experimental: same armor record, request 3D rebuild once. Not a per-frame hook.
   nativeLight.Clear();nativeLightActive=false;
   p->DoReset3D(false);needsRefresh=false;
 }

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
void RevealHud(Clock::time_point now){hudUntil=now+std::chrono::seconds(state.config.hudSeconds);} // lock held
std::int64_t Millis(Clock::time_point now){
 return std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
}
bool OarLoaded(){return GetModuleHandleW(L"OpenAnimationReplacer.dll")!=nullptr;}
RE::TESGlobal* MotionSelector(){
 auto* data=RE::TESDataHandler::GetSingleton();
 return data?data->LookupForm<RE::TESGlobal>(kOarSelectorLocal,plugin):nullptr;
}
void ClearOarMotion(bool force=false){
 const bool previous=oarMotionActive.exchange(false);
 if(previous&&NeedsHostStop(oarIdleEnded.load())){
  auto* player=RE::PlayerCharacter::GetSingleton();
  if(player&&player->Get3D(false))player->NotifyAnimationGraph(RE::BSFixedString(kHostStop));
 }
 if(force||previous){if(auto* global=MotionSelector())global->value=0.0f;}
 oarIdleEnded=false;
}
bool HasOarReplacement(int id){
 if(id<1||id>9||!OarLoaded())return false;
 std::error_code ec;
 auto path=std::filesystem::path(L"Data/meshes/actors/character/animations/OpenAnimationReplacer/DynamicWearableLantern")/
  kOarFolders[id-1];
 return std::filesystem::is_regular_file(path/L"config.json",ec)&&
  std::filesystem::is_regular_file(path/L"OffsetCarryBucket.hkx",ec);
}
bool AnimSafe(RE::PlayerCharacter* actor){
 if(!actor||actor->IsWeaponDrawn()||actor->IsSprinting())return false;
 auto* camera=RE::PlayerCamera::GetSingleton();
 if(!camera||camera->IsInFirstPerson())return false;
 float speed=0.0f;
 return !actor->GetGraphVariableFloat(RE::BSFixedString("Speed"),speed)||speed<16.0f;
}
class CueListener final:public RE::BSTEventSink<RE::BSAnimationGraphEvent>{
 public:
 RE::BSEventNotifyControl ProcessEvent(const RE::BSAnimationGraphEvent* e,RE::BSTEventSource<RE::BSAnimationGraphEvent>*) override{
  if(!e||e->holder!=RE::PlayerCharacter::GetSingleton())return RE::BSEventNotifyControl::kContinue;
  const auto expected=expectedMarker.load();
  const std::string_view tag=e->tag.c_str();
  if(!oarMotionActive.load())return RE::BSEventNotifyControl::kContinue;
  const std::string_view payload=e->payload.c_str();
  if(tag==kHostStop)oarIdleEnded=true;
  if(tag=="OAR"&&((expected==ActionCue::Ignite&&payload=="DWL_LanternOnCue")||
     (expected==ActionCue::Snuff&&payload=="DWL_LanternOffCue")))actionMarker=true;
  return RE::BSEventNotifyControl::kContinue;
 }
};
CueListener cueListener;
bool StartOarMotion(RE::PlayerCharacter* actor,int position,MotionVerb verb){
 const auto id=OarMotionID(position,verb);
 if(oarMotionActive.load()||!AnimSafe(actor)||!HasOarReplacement(id))return false;
 auto* global=MotionSelector();
 if(!global)return false;
 actor->AddAnimationGraphEventSink(&cueListener);
 oarIdleEnded=false;oarMotionActive=true;oarStarted=Clock::now();
 oarDeadline=oarStarted+std::chrono::milliseconds(MotionLeaseMs(verb));
 global->value=static_cast<float>(id);
 if(actor->NotifyAnimationGraph(RE::BSFixedString(kHostIdle)))return true;
 ClearOarMotion();return false;
}
void StopAction(bool interrupt){
 expectedMarker=ActionCue::None;
 actionMarker=false;actionPending=false;action.cancel();
 if(interrupt){
  ClearOarMotion();deferredToggle=false;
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
void RequestAction(RE::PlayerCharacter* actor){
 if(action.active())return;
 if(oarMotionActive.load()||equipCueUntil!=Clock::time_point{}){deferredToggle=true;return;}
 bool lit,empty,autoRefill;int position;
 {std::scoped_lock g(lock);lit=state.lit;empty=!state.fuel;autoRefill=state.config.autoRefill;position=state.config.position;}
 if(!lit&&empty&&!autoRefill){Status("Lantern is empty. Refill it with Lantern Oil.");return;}
 if(!lit&&empty){
  auto* data=RE::TESDataHandler::GetSingleton();
  auto* oil=data?data->LookupForm<RE::TESObjectMISC>(oilLocal,plugin):nullptr;
  if(!oil){Status("Lantern Oil form missing.");return;}
  const auto inventory=actor->GetInventoryCounts([&](RE::TESBoundObject& item){return &item==oil;});
  const auto it=inventory.find(oil);
  if(it==inventory.end()||it->second<=0){Status("No Lantern Oil in inventory.");return;}
 }
 const auto cue=lit?ActionCue::Snuff:ActionCue::Ignite;
 action.begin(cue,Millis(Clock::now()));actionPending=true;
 actionMarker=false;
 expectedMarker=cue;
 action.waitForMarker=StartOarMotion(actor,position,lit?MotionVerb::Snuff:MotionVerb::Ignite);
 if(!action.waitForMarker)expectedMarker=ActionCue::None;
 if(!action.waitForMarker){
  action.markAudio(Millis(Clock::now()));PlayActionSound(actor,cue);
 }
}
bool Refill(RE::PlayerCharacter* p, bool relight){
 if(!ConsumeOil(p)){Status("No Lantern Oil in inventory.");return false;}
 {std::scoped_lock g(lock);state.Refill();if(relight)state.lit=true;RevealHud(Clock::now());}
 Status("Refilled with 1 Lantern Oil.");
 return true;
}
bool AdvanceAction(RE::PlayerCharacter* actor,bool safe,Clock::time_point now){
 if(!action.active())return false;
 if(!safe){StopAction(true);return false;}
 const auto ms=Millis(now);
 if(action.audioDue(ms)){
  action.markAudio(ms);PlayActionSound(actor,action.action);
 }
 action.marker=actionMarker.load()||oarIdleEnded.load();
 if(!action.ready(ms))return false;
 const auto cue=action.action;
 // The host lease exits independently, so a light cue never resets the pose.
 StopAction(false);
 if(cue==ActionCue::Ignite){
  bool empty,autoRefill;
  {std::scoped_lock g(lock);empty=!state.fuel;autoRefill=state.config.autoRefill;}
  if(empty&&(!autoRefill||!Refill(actor,false))){Status("Lantern is empty. Refill it with Lantern Oil.");return false;}
 }
 {
  std::scoped_lock g(lock);
  const bool on=cue==ActionCue::Ignite;
  if(state.lit==on)return false;
  state.lit=on;RevealHud(now);
 }
 lastTick=now;wasBurning=false;
 return true;
}
bool SyncFlame(RE::PlayerCharacter* actor,int kind,bool on){
 if(!actor)return false;
 static const RE::BSFixedString iron("DWL_Test_DWL_FlameVisual");
 static const RE::BSFixedString nordic("DWL_Nordic_FlameVisual");
 auto* third=actor->Get3D(false);
 auto* first=actor->Get3D(true);
 bool found=false;
 for(auto* root:{third,first==third?nullptr:first}){
  if(!root)continue;
  if(auto* node=root->GetObjectByName(iron)){node->SetAppCulled(!on||kind!=0);found|=kind==0;}
  if(auto* node=root->GetObjectByName(nordic)){node->SetAppCulled(!on||kind!=1);found|=kind==1;}
 }
 return found;
}
bool SyncLight(RE::PlayerCharacter* actor,int kind){
 Session snapshot;{std::scoped_lock g(lock);snapshot=state;}
 nativeLightActive=nativeLight.Sync(actor,snapshot.lit&&kind>=0,snapshot.config.position,kind,
    ComputeLightSettings(snapshot.config,snapshot.fuel));
 return SyncFlame(actor,kind,snapshot.lit);
}
void Tick(){
 FlushSettings();
 auto* p=RE::PlayerCharacter::GetSingleton();
 const auto now=Clock::now();
 const bool playable=p&&p->Get3D(false)&&!p->IsDead()&&!Paused()&&!menuOpen.load();
 const int kind=playable?WornLantern(p):-1;
 const bool worn=kind>=0;
 if(!playable){
  if(action.active())StopAction(true);
  ClearOarMotion();deferredToggle=false;equipCueUntil={};
  auto* ui=RE::UI::GetSingleton();
  if(!p||!p->Get3D(false)||p->IsDead()||!ui||ui->IsMenuOpen("Main Menu")||ui->IsMenuOpen("Loading Menu")){
   nativeLight.Clear();nativeLightActive=false;
  }else if(menuOpen.load()&&nativeLight.IsRegistered()){
   Session snapshot;{std::scoped_lock g(lock);snapshot=state;}
   nativeLight.UpdateTuning(ComputeLightSettings(snapshot.config,snapshot.fuel));
  }
  std::scoped_lock g(lock);hudPlayable=false;lastTick=now;wasBurning=false;
  return;
 }
 const bool canChange=worn&&SafeRefresh(p);
 const bool switched=kind>=0&&lastLanternKind>=0&&kind!=lastLanternKind;
 if(switched){if(action.active())StopAction(true);ClearOarMotion();deferredToggle=false;}
 bool equipAnim=false;
 {
  std::scoped_lock g(lock);
  equipAnim=equipObserved&&worn&&(!equipped||switched);
 }
 equipObserved=true;
 if(equipAnim&&canChange&&OarLoaded())equipCueUntil=now+std::chrono::milliseconds(800);
 if(!worn){ClearOarMotion();deferredToggle=false;equipCueUntil={};}
 auto dt=std::chrono::duration_cast<std::chrono::milliseconds>(now-lastTick).count();
 if(lastTick==Clock::time_point{}||dt<0||dt>1500)dt=0;
 lastTick=now;
 bool empty=false, autoRefill=false, partial=false;
 {
  std::scoped_lock g(lock);
  hudPlayable=true;
  if(worn&&(!equipped||switched))RevealHud(now);
  if((switched||(!worn&&equipped))&&state.lit){state.lit=false;}
  equipped=worn;
  if(canChange&&wasBurning)empty=state.Burn(static_cast<std::uint32_t>(dt));
  autoRefill=state.config.autoRefill;
  partial=state.fuel<Capacity(state.config);
 }
 if(canChange){
  const bool manual=refillRequested.exchange(false);
  if((manual&&partial)||(empty&&autoRefill)){
   if(Refill(p,empty))empty=false;
  }
 } else if(!worn&&refillRequested.exchange(false))Status("Equip the DWL lantern first.");
 if(empty){
  {std::scoped_lock g(lock);RevealHud(now);}
  Status("Lantern out of fuel.");
 }
 {std::scoped_lock g(lock);wasBurning=canChange&&state.lit;}
 if(empty&&action.action==ActionCue::Snuff)StopAction(true);
 // Read the audio/light cue before releasing the animation lease.
 AdvanceAction(p,canChange,now);
 if(oarMotionActive.load()&&(!canChange||!AnimSafe(p)||now>=oarDeadline||
    (oarIdleEnded.load()&&now-oarStarted>=std::chrono::milliseconds(740))))ClearOarMotion();
 const bool modelChanged=kind!=lastLanternKind;
 lastLanternKind=kind;
 if(modelChanged||pending.load()||needsRefresh.load())Apply();
 const bool flameReady=SyncLight(p,kind);
 if(equipCueUntil!=Clock::time_point{}){
  if(!canChange||now>=equipCueUntil)equipCueUntil={};
  else if(flameReady&&!needsRefresh.load()){
   int position;{std::scoped_lock g(lock);position=state.config.position;}
   equipCueUntil={};StartOarMotion(p,position,MotionVerb::Equip);
  }
 }
 if(deferredToggle&&canChange&&!action.active()&&!oarMotionActive.load()&&equipCueUntil==Clock::time_point{}){
  deferredToggle=false;RequestAction(p);
 }
}
VOID CALLBACK Timer(PVOID,BOOLEAN){
 if(!ready.load())return;
 if(!actionPending.load()&&!oarMotionActive.load()&&timerPulse.fetch_add(1)%5!=0)return;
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
     if(Paused()||menuOpen.load())return;
     if(WornLantern(p)<0){Status("Equip a DWL lantern first.");return;}
     if(!SafeRefresh(p)){Status("Cannot toggle during combat, swimming, riding or unloaded 3D in this test.");return;}
     RequestAction(p);
     return;
   }
   Apply(force);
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
 TextUnformatted("Two wearable lanterns / three mount presets / shared fuel tank");
 if(Button("Back Right"))draft.position=0;
 SameLine();if(Button("Front Right"))draft.position=1;
 SameLine();if(Button("Front Left"))draft.position=2;
 const char* positions[]={"Back Right","Front Right","Front Left"};
 TextUnformatted(positions[Normalize(draft).position]);
 const auto keyText=std::string("Current toggle key: ")+KeyLabel(active.config.hotkey);
 TextUnformatted(keyText.c_str());
 if((frameworkInput.load()||sinkReady.load())&&menuOpen.load()&&Button(armed?"Restart key capture":"Rebind toggle key")){
  std::scoped_lock g(lock);capture.Begin();
 }
 if(armed){
  TextUnformatted("Press the new key. Escape cancels. Do not use the framework menu key.");
  if(Button("Cancel capture")){std::scoped_lock g(lock);capture.Cancel();}
 }
 // Number input remains available even if an older SMF intercepts keyboard capture.
 int keyCode=draft.hotkey;
 if(InputInt("Toggle key (DX code / fallback)",&keyCode,0,0,ImGuiInputTextFlags_EnterReturnsTrue)&&keyCode>=2&&keyCode<=255)draft.hotkey=keyCode;
 SliderInt("Burn time per oil (minutes)",&draft.burnMinutes,1,180);
 Checkbox("Automatically refill when empty",&draft.autoRefill);
 SliderInt("Light range",&draft.lightRadius,100,700);
 SliderInt("Light brightness",&draft.lightBrightness,25,250,"%d%%");
 TextUnformatted("Brightness fades automatically below 30% fuel.");
 if(Button("HUD Always"))draft.hudMode=Always;
 SameLine();if(Button("HUD Events"))draft.hudMode=EventOnly;
 SameLine();if(Button("HUD Off"))draft.hudMode=Off;
 const char* modes[]={"HUD always visible while worn","HUD on equip, refill and ON / OFF","HUD hidden"};
 TextUnformatted(modes[Normalize(draft).hudMode]);
 SliderInt("Event HUD duration (seconds)",&draft.hudSeconds,1,30);
 const bool xChanged=SliderInt("HUD horizontal position",&draft.hudX,0,100,"%d%%");
 const bool yChanged=SliderInt("HUD vertical position",&draft.hudY,0,100,"%d%%");
 bool preview=previewHud.load();
 if(Checkbox("Preview HUD position",&preview))previewHud=preview;
 if(xChanged||yChanged)previewHud=true;
 if(Button("Refill with one Lantern Oil")){refillRequested=true;Status("Close the menu to refill.");}
 if(Button("Restore defaults"))draft=Settings{};
 if(draft!=active.config)ChangeConfig(draft);
 FlushSettings();
 if(writeFailed)TextUnformatted("INI write failed; settings still apply to this game session.");
 else TextUnformatted("Changes save automatically. Model position updates after this menu closes.");
 Separator();
 TextUnformatted(active.lit?"Requested state: ON":"Requested state: OFF");
 TextUnformatted(info.c_str());
 char meter[16];std::snprintf(meter,sizeof(meter),"%u%%",FuelPercent(active.fuel,active.config));
 ProgressBar(static_cast<float>(active.fuel)/Capacity(active.config),ImVec2(180,0),meter);
 TextUnformatted("Buy Lantern Oil at general-goods stores or craft it at a forge.");
 const auto merchantInfo=std::string("General merchant stock bases linked: ")+std::to_string(stockedVendorBases.load());
 TextUnformatted(merchantInfo.c_str());
 TextUnformatted(OarLoaded()?"Open Animation Replacer loaded: third-person DWL moves enabled.":"Open Animation Replacer absent: sound and light still work, no custom motion.");
 TextUnformatted(nativeLightActive.load() ? "DWL native light: registered" : "DWL native light: idle");
 TextUnformatted(GetModuleHandleW(L"hdtSMP64.dll") ?
  "HDT-SMP DLL loaded. DWL meshes have a ring-pivot rig." :
  "HDT-SMP DLL not loaded. Install the Skyrim SE 1.5.97 build for swing.");
}
void __stdcall DrawHud(){
 using namespace ImGuiMCP;
 Session view;float opacity=1.0f;const bool preview=menuOpen.load()&&previewHud.load();
 {
  std::scoped_lock g(lock);
  if(!preview&&(menuOpen.load()||!ready.load()||!ShowHud(state.config,equipped,hudPlayable,Clock::now()<hudUntil)))return;
  view=state;
  if(!preview&&view.config.hudMode==EventOnly)opacity=EventOpacity(
   std::chrono::duration_cast<std::chrono::milliseconds>(hudUntil-Clock::now()).count());
 }
 if(opacity<=0.0f)return;
 if(!preview&&SKSEMenuFramework::IsAnyBlockingWindowOpened())return;
 auto* io=GetIO();
 auto* draw=GetForegroundDrawList();
 if(!io||!draw||io->DisplaySize.x<240||io->DisplaySize.y<160)return;
 const float scale=std::clamp(io->DisplaySize.y/1080.0f,0.85f,1.65f);
 const auto anchor=HudAnchor(io->DisplaySize.x,io->DisplaySize.y,190.0f*scale,42.0f*scale,view.config);
 const auto xy=[=](float x,float offset){return ImVec2(anchor.x+(x-22.0f)*scale,anchor.y+offset*scale);};
 const float fraction=static_cast<float>(view.fuel)/Capacity(view.config);
 const auto color=[opacity](int r,int g,int b,int a){return IM_COL32(r,g,b,static_cast<unsigned>(a*opacity));};
 ImDrawListManager::AddRectFilled(draw,xy(22,0),xy(212,42),color(12,14,18,208),5.0f,0);
 ImDrawListManager::AddRectFilled(draw,xy(32,26),xy(202,32),color(70,72,76,255),2.0f,0);
 if(fraction>0.0f)
  ImDrawListManager::AddRectFilled(draw,xy(32,26),xy(32+170*fraction,32),
    fraction<0.2f?color(225,102,72,255):color(230,182,94,255),2.0f,0);
 char label[32];
 if(preview)std::snprintf(label,sizeof(label),"Lantern HUD preview");
 else std::snprintf(label,sizeof(label),"Lantern %s  %u%%",view.lit?"ON":"OFF",FuelPercent(view.fuel,view.config));
 ImDrawListManager::AddText(draw,xy(32,5),color(245,237,219,255),label);
}
void RegisterMenu(){
 if(!SKSEMenuFramework::IsInstalled()||!GetMenuFrameworkModule())return;
 if(!GetMenuFrameworkFunction<SKSEMenuFramework::Model::RegisterEventFuction>("RegisterEventPriority")||!GetMenuFrameworkFunction<SKSEMenuFramework::Model::AddSectionItemFunction>("AddSectionItem")){Status("Unsupported Menu Framework API.");return;}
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
 SKSEMenuFramework::SetSection("Dynamic Wearable Lantern");SKSEMenuFramework::AddSectionItem("Lantern settings",Render);
}
void ResetTransient(){
 FlushSettings(true);previewHud=false;
 StopAction(true);ClearOarMotion(true);equipObserved=false;equipCueUntil={};lastLanternKind=-1;
 ++generation;ready=false;menuOpen=false;pending=false;needsRefresh=false;refillRequested=false;
 nativeLight.Clear();nativeLightActive=false;
 std::scoped_lock g(lock);
 capture.Cancel();restore.reset();equipped=false;hudPlayable=false;hudUntil={};lastTick={};wasBurning=false;
}
void BeginSession(){
 {
  std::scoped_lock g(lock);
  state.Load(ReadSettings());capture.Cancel();
  if(restore){state.Restore(restore->fuel,restore->lit==1);restore.reset();}
 }
 ready=true;menuOpen=false;pending=true;needsRefresh=true;Queue(false,true);
}
void Save(SKSE::SerializationInterface* io){
 if(!ready.load())return;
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
  stockedVendorBases=InstallMerchantOil(plugin);
  if(auto* h=RE::TESDataHandler::GetSingleton()){
   auto* oil=h->LookupForm<RE::TESObjectMISC>(oilLocal,plugin);
   auto* vanilla=RE::TESForm::LookupByID<RE::IngredientItem>(0x000F11C0);
   if(oil&&vanilla){if(const auto* path=vanilla->GetModel();path&&*path)oil->SetModel(path);}
  }
  {std::scoped_lock g(lock);state.Load(ReadSettings());}break;
 case SKSE::MessagingInterface::kPreLoadGame:ResetTransient();break;
 case SKSE::MessagingInterface::kPostLoadGame:if(m->data)BeginSession();break;
 case SKSE::MessagingInterface::kNewGame:ResetTransient();BeginSession();break;
 default:break;
 }}
}
SKSEPluginLoad(const SKSE::LoadInterface* skse){
 if(skse->RuntimeVersion()!=REL::Version{1,5,97,0})return false;
 SKSE::Init(skse);ini=std::filesystem::absolute(L"Data/SKSE/Plugins/DWL.ini").wstring();
 {std::scoped_lock g(lock);state.Load(ReadSettings());}
 auto* m=SKSE::GetMessagingInterface();
 auto* serialization=SKSE::GetSerializationInterface();
 if(!m||!SKSE::GetTaskInterface()||!serialization)return false;
 if(!CreateTimerQueueTimer(&tickTimer,nullptr,Timer,nullptr,50,50,WT_EXECUTEDEFAULT))return false;
 if(!m->RegisterListener(Message)){DeleteTimerQueueTimer(nullptr,tickTimer,INVALID_HANDLE_VALUE);return false;}
 serialization->SetUniqueID(kSerializationID);
 serialization->SetSaveCallback(Save);
 serialization->SetLoadCallback(Load);
 serialization->SetRevertCallback([](SKSE::SerializationInterface*){ResetTransient();});
 return true;
}
