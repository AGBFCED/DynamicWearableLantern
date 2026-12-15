"""Compile isolated actual Plugin.cpp mount entrypoints with a fake engine."""
import pathlib, re, subprocess, tempfile
p=pathlib.Path(__file__).resolve().parent.parent
s=(p/'Source/Plugin.cpp').read_text()
def body(name):
 m=re.search(r'^(?:bool|void) '+name+r'\(.*?\)\{',s,re.M)
 depth=1
 end=m.end()
 while depth:
  depth+=(s[end]=='{')-(s[end]=='}')
  end+=1
 return s[m.start():end]
code=r'''
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstring>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <vector>
#include "State.h"
using namespace dwl;
using Clock=std::chrono::steady_clock;
std::atomic_bool ready{true},menuOpen{false},pending{false},needsRefresh{false},nativeLightActive{false};
std::atomic_uint64_t generation{0};
std::mutex lock; Session state;
std::uint64_t configRevision=0; bool settingsDirty=false; Clock::time_point settingsDue{},flameNextCheck{};
bool dead=false,has3D=true,riding=false,combat=false,swim=false,paused=false,motion=false;
bool cue=false,litSync=false; int culls=0,syncs=0,resets=0,worn=0;
struct {bool active(){return cue;}} action;
struct {void Clear(){}} nativeLight;
namespace livearm{bool Active(){return motion;}}
namespace RE{
struct TESObjectARMA{struct Model{
 std::string model;const char* GetModel(){return model.c_str();}
 void SetModel(const char* path){model=path;}
};Model bipedModels[2];};
struct PlayerCharacter{
 bool Get3D(bool){return has3D;}
 bool IsDead(){return dead;} bool IsInCombat(){return combat;}
 bool IsSwimming(){return swim;} bool IsOnMount(){return riding;}
 void DoReset3D(bool){++resets;}
 static PlayerCharacter* GetSingleton(){static PlayerCharacter p;return &p;}
};
}
RE::TESObjectARMA addon[2]; const int addons[]={0,1};
template<class T>T* Form(int kind){return &addon[kind];}
int WornLantern(RE::PlayerCharacter*){return worn;}
bool Paused(){return paused;}
void Status(std::string){}
void UpdateEmbeddedFlame(RE::PlayerCharacter*,int,bool lit,Clock::time_point){++culls;litSync=lit;}
void SyncLight(RE::PlayerCharacter*,int){++syncs;}
namespace SKSE{
struct Tasks{std::vector<std::function<void()>> queue;void AddTask(std::function<void()> task){queue.push_back(task);}
void drain(){auto q=std::move(queue);queue.clear();for(auto& f:q)f();}};
Tasks* GetTaskInterface(){static Tasks tasks;return &tasks;}
}
void QueueMountPreview();
'''
for fn in ('ChangeConfig','SafeModelRefresh','SafeRefresh','Apply','PreviewMount','QueueMountPreview'):
 code+=body(fn)+'\n'
code+=r'''
int main(){
 auto drain=[](){SKSE::GetTaskInterface()->drain();};
 auto set=[](int pos){Settings s=state.config;s.position=pos;ChangeConfig(s);};
 auto* p=RE::PlayerCharacter::GetSingleton();
 menuOpen=true;
 state.lit=true;
 set(1);
 assert(resets==0&&pending&&settingsDirty&&SafeModelRefresh(p)&&!SafeRefresh(p));
 drain();
 assert(resets==1&&!pending&&litSync&&culls==1&&syncs==1&&state.lit);
 assert(addon[0].bipedModels[0].model==EmbeddedModelPath(0,1));
 assert(addon[1].bipedModels[1].model==EmbeddedModelPath(1,1));
 set(1);assert(SKSE::GetTaskInterface()->queue.empty());
 paused=true;set(2);drain();assert(resets==1&&pending&&state.lit);
 paused=false;PreviewMount(p,Clock::now());assert(resets==2&&!pending&&litSync);
 combat=true;set(0);drain();assert(resets==2&&pending);
 combat=false;set(1);set(0);drain();assert(resets==3&&!pending);
 motion=true;set(2);drain();assert(resets==3&&pending);
 motion=false;cue=true;PreviewMount(p,Clock::now());assert(resets==3&&pending);
 cue=false;PreviewMount(p,Clock::now());assert(resets==4&&!pending);
 set(1);++generation;drain();assert(resets==4&&pending);
}
'''
with tempfile.TemporaryDirectory() as tt:
 f=pathlib.Path(tt)/'mount.cpp'; f.write_text(code)
 exe=f.with_suffix('')
 subprocess.run(['g++','-std=c++20','-Wall','-Wextra','-I'+str(p/'Source'),str(f),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
print('PASS: actual entrypoints queue live changes, retain fuel/lit state, delay while paused/in combat/gesture active, coalesce edits, ignore stale session.')
