#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <Windows.h>
#include <atomic>
#include <filesystem>
#include <mutex>
#include <string>
#include <cstdint>
#include <cstring>
#include "State.h"
#include "SKSEMenuFramework.h"

namespace {
using namespace dwl;
constexpr auto plugin="DynamicWearableLantern.esp";
constexpr RE::FormID armorLocal=0x801, addonLocal=0x800;
std::mutex lock;
Session state;
Capture capture;
std::wstring ini;
std::atomic_bool ready{false}, menuOpen{false}, pending{false}, needsRefresh{false}, sinkReady{false};
std::atomic_uint64_t generation{0};
std::string status="Load a game first.";
void Status(std::string s){std::scoped_lock g(lock);status=std::move(s);}
Settings ReadSettings(){auto get=[](const wchar_t* k,int d){return static_cast<int>(GetPrivateProfileIntW(L"Runtime",k,GetPrivateProfileIntW(L"DWL",k,d,ini.c_str()),ini.c_str()));};return Normalize({get(L"Position",0),get(L"Hotkey",38)});}
bool WriteSettings(Settings s){
 std::wstring section=L"Position="+std::to_wstring(s.position);section.push_back(L'\0');section+=L"Hotkey="+std::to_wstring(s.hotkey);section.push_back(L'\0');section.push_back(L'\0');
 return WritePrivateProfileSectionW(L"Runtime",section.c_str(),ini.c_str())!=0;
}
RE::TESObjectARMO* Armor(){auto* h=RE::TESDataHandler::GetSingleton();return h?h->LookupForm<RE::TESObjectARMO>(armorLocal,plugin):nullptr;}
RE::TESObjectARMA* Addon(){auto* h=RE::TESDataHandler::GetSingleton();return h?h->LookupForm<RE::TESObjectARMA>(addonLocal,plugin):nullptr;}
bool Worn(RE::PlayerCharacter* p,RE::TESObjectARMO* a){return p&&a&&p->GetWornArmor(a->GetFormID())==a;}
bool Paused(){auto* ui=RE::UI::GetSingleton();return !ui||ui->GameIsPaused()||ui->IsMenuOpen("Console")||ui->IsMenuOpen("Main Menu")||ui->IsMenuOpen("Loading Menu");}
bool SafeRefresh(RE::PlayerCharacter* p){return p&&p->Get3D(false)&&!p->IsDead()&&!p->IsOnMount()&&!p->IsInCombat()&&!p->IsSwimming()&&!Paused()&&!menuOpen.load();}
void Apply(bool force=false){
 if(!ready.load())return;
 auto* a=Armor();auto* aa=Addon();auto* p=RE::PlayerCharacter::GetSingleton();
 if(!a||!aa){Status("DWL ESP / forms missing. Check mod installation.");pending=false;needsRefresh=false;return;}
 Session snapshot;{std::scoped_lock g(lock);snapshot=state;}
 const char* path=snapshot.Path();
 bool changed=false;
 for(auto& model:aa->bipedModels){const char* old=model.GetModel();if(!old||std::strcmp(old,path)!=0){model.SetModel(path);changed=true;}}
 if(changed||force)needsRefresh=true;
 pending=false;
 if(!Worn(p,a)){needsRefresh=false;Status("Model selected; equip the single DWL lantern.");return;}
 if(needsRefresh.load()){
   if(!SafeRefresh(p)){pending=true;Status("Refresh deferred. Close menus / finish combat, swim or riding, then move or press the key.");return;}
   p->DoReset3D(false);needsRefresh=false;
 }
 Status(std::string("Requested model: ")+path+". Verify in game; re-equip the SAME item if cached.");
}
void Queue(bool toggle=false,bool force=false){
 auto* tasks=SKSE::GetTaskInterface();if(!tasks)return;
 auto token=generation.load();
 tasks->AddTask([token,toggle,force](){
   if(token!=generation.load()||!ready.load())return;
   if(toggle){
     auto* p=RE::PlayerCharacter::GetSingleton();auto* a=Armor();
     if(Paused()||menuOpen.load())return;
     if(!Worn(p,a)){Status("Equip the DWL lantern first.");return;}
     if(!SafeRefresh(p)){Status("Cannot toggle during combat, swimming, riding or unloaded 3D in this test.");return;}
     {std::scoped_lock g(lock);state.Toggle(true);}
   }
   Apply(force);
 });
}
class InputSink final:public RE::BSTEventSink<RE::InputEvent*> {
 public: RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* events,RE::BSTEventSource<RE::InputEvent*>*) override {
   if(!events)return RE::BSEventNotifyControl::kContinue;
   if(menuOpen.load()){
      std::scoped_lock g(lock);for(auto* e=*events;e;e=e->next){auto* b=e->AsButtonEvent();if(b&&capture.Feed(static_cast<int>(b->GetIDCode()),b->IsDown(),b->GetDevice()==RE::INPUT_DEVICE::kKeyboard))break;}
      return RE::BSEventNotifyControl::kContinue;
   }
   if(!ready.load()||Paused())return RE::BSEventNotifyControl::kContinue;
   int key;{std::scoped_lock g(lock);key=state.config.hotkey;}
   bool toggle=false, pressed=false;
   for(auto* e=*events;e;e=e->next){auto* b=e->AsButtonEvent();if(!b||!b->IsDown())continue;pressed=true;if(b->GetDevice()==RE::INPUT_DEVICE::kKeyboard&&static_cast<int>(b->GetIDCode())==key){toggle=true;break;}}
   if(toggle)Queue(true);else if(pressed&&pending.exchange(false))Queue();
   return RE::BSEventNotifyControl::kContinue;
 }
};
InputSink sink;
void __stdcall OnMenu(SKSEMenuFramework::Model::EventType e){
 if(e==SKSEMenuFramework::Model::kOpenMenu)menuOpen=true;
 if(e==SKSEMenuFramework::Model::kCloseMenu){menuOpen=false;{std::scoped_lock g(lock);capture.Cancel();}if(pending.load())Queue();}
}
void __stdcall Render(){
 using namespace ImGuiMCP;
 Session active;std::string info;int captured;bool armed;
 {std::scoped_lock g(lock);active=state;info=status;captured=capture.Take();armed=capture.armed;}
 static Settings draft=active.config;
 static std::string feedback;
 if(captured>=0)draft.hotkey=captured;
 TextUnformatted("One wearable item / three mount presets");
 if(Button("Back Right"))draft.position=0;
 if(Button("Front Right"))draft.position=1;
 if(Button("Front Left"))draft.position=2;
 const char* positions[]={"Back Right","Front Right","Front Left"};
 TextUnformatted(positions[Normalize(draft).position]);
 InputInt("Toggle key (DX scan code)",&draft.hotkey);
 if(sinkReady.load()&&menuOpen.load()&&Button(armed?"Restart key capture":"Press a key to bind")){std::scoped_lock g(lock);capture.Begin();}
 if(armed){TextUnformatted("Press a key; Escape cancels. Avoid the framework menu key.");if(Button("Cancel capture")){std::scoped_lock g(lock);capture.Cancel();}}
 if(Button("Restore defaults"))draft=Settings{};
 if(Button("Save / Apply after closing menu")){
   if(armed)feedback="Finish key capture first.";
   else if(draft.hotkey<2||draft.hotkey>255)feedback="Choose scan code 2-255.";
   else if(!WriteSettings(Normalize(draft)))feedback="INI write failed; active settings unchanged.";
   else{{std::scoped_lock g(lock);state.Change(draft);}pending=true;feedback="Saved. Close menu to apply.";}
 }
 if(Button("Retry same-item model refresh")){needsRefresh=true;pending=true;}
 TextUnformatted(feedback.c_str());Separator();
 TextUnformatted(active.lit?"Requested state: ON":"Requested state: OFF");
 TextUnformatted(info.c_str());
 TextUnformatted("Lighting: optional Light Placer test config. No fuel / HUD / SMP yet.");
}
void RegisterMenu(){
 if(!SKSEMenuFramework::IsInstalled()||!GetMenuFrameworkModule())return;
 if(!GetMenuFrameworkFunction<SKSEMenuFramework::Model::RegisterEventFuction>("RegisterEventPriority")||!GetMenuFrameworkFunction<SKSEMenuFramework::Model::AddSectionItemFunction>("AddSectionItem")){Status("Unsupported Menu Framework API.");return;}
 static auto* listener=SKSEMenuFramework::AddEvent(OnMenu,0.0f);(void)listener;
 SKSEMenuFramework::SetSection("Dynamic Wearable Lantern");SKSEMenuFramework::AddSectionItem("Lantern settings",Render);
}
void BeginSession(){
 {std::scoped_lock g(lock);state.Load(ReadSettings());capture.Cancel();}
 ready=true;menuOpen=false;pending=true;needsRefresh=true;Queue(false,true);
}
void Message(SKSE::MessagingInterface::Message* m){if(!m)return;switch(m->type){
 case SKSE::MessagingInterface::kPostPostLoad:RegisterMenu();break;
 case SKSE::MessagingInterface::kInputLoaded:if(auto* input=RE::BSInputDeviceManager::GetSingleton();input&&!sinkReady.exchange(true))input->AddEventSink(&sink);break;
 case SKSE::MessagingInterface::kDataLoaded:
  {std::scoped_lock g(lock);state.Load(ReadSettings());}break;
 case SKSE::MessagingInterface::kPreLoadGame:++generation;ready=false;menuOpen=false;pending=false;needsRefresh=false;{std::scoped_lock g(lock);capture.Cancel();}break;
 case SKSE::MessagingInterface::kPostLoadGame:if(m->data)BeginSession();break;
 case SKSE::MessagingInterface::kNewGame:++generation;BeginSession();break;
 default:break;
 }}
}
SKSEPluginLoad(const SKSE::LoadInterface* skse){
 if(skse->RuntimeVersion()!=REL::Version{1,5,97,0})return false;
 SKSE::Init(skse);ini=std::filesystem::absolute(L"Data/SKSE/Plugins/DWL.ini").wstring();
 {std::scoped_lock g(lock);state.Load(ReadSettings());}
 auto* m=SKSE::GetMessagingInterface();return m&&SKSE::GetTaskInterface()&&m->RegisterListener(Message);
}
