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
#include <type_traits>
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
struct TESObjectARMO{};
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
RE::TESObjectARMA addon[2]; RE::TESObjectARMO armor[2]; const int addons[]={0,1},armors[]={0,1};
template<class T>T* Form(int kind){if constexpr(std::is_same_v<T,RE::TESObjectARMA>)return &addon[kind];else return &armor[kind];}
bool rigCompatible=true;int livePos=0,moves=0;
bool ApplyLiveMount(RE::PlayerCharacter*,RE::TESObjectARMO*,RE::TESObjectARMA*,int,int pos,bool move){if(!rigCompatible)return false;if(move){livePos=pos;++moves;}return livePos==pos;}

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
code+=s[s.index('enum class MountFeedback'):s.index('std::atomic_bool queued')]+ '\n'
for fn in ('ChangeConfig','SafeModelRefresh','SafeRefresh','Apply','PreviewMount','QueueMountPreview'):
 code+=body(fn)+'\n'
code+=r'''
int main(){
 auto drain=[](){SKSE::GetTaskInterface()->drain();};
 auto set=[](int pos){Settings s=state.config;s.position=pos;ChangeConfig(s);};
 auto preview=[](){PreviewMount(RE::PlayerCharacter::GetSingleton(),Clock::now());};
 auto expire=[](){mountReviewAt=Clock::now()-std::chrono::milliseconds(1);};
 menuOpen=true;state.lit=true;state.fuel=3210;
 set(1);assert(pending&&moves==0);drain();
 assert(moves==1&&livePos==1&&resets==0&&needsRefresh&&mountFeedback==MountFeedback::WaitingClone);
 preview();assert(needsRefresh&&mountFeedback==MountFeedback::WaitingClone);
 expire();preview();assert(!needsRefresh&&mountFeedback==MountFeedback::Verified&&litSync);
 paused=true;set(2);drain();assert(pending&&moves==1&&mountFeedback==MountFeedback::Paused);
 set(0);drain();assert(pending&&moves==1&&mountFeedback==MountFeedback::Paused);
 paused=false;preview();assert(livePos==0&&moves==2&&mountFeedback==MountFeedback::WaitingClone&&resets==0);
 expire();preview();assert(mountFeedback==MountFeedback::Verified);
 combat=true;set(2);drain();assert(pending&&moves==2&&mountFeedback==MountFeedback::Unsafe);
 combat=false;set(1);drain();assert(livePos==1&&moves==3&&resets==0);
 expire();preview();assert(mountFeedback==MountFeedback::Verified);
 rigCompatible=false;set(2);drain();assert(livePos==1&&resets==1&&needsRefresh&&mountFeedback==MountFeedback::WaitingClone);
 preview();preview();assert(resets==1&&needsRefresh);
 expire();preview();assert(resets==1&&!needsRefresh&&mountFeedback==MountFeedback::Incompatible);
 set(0);++generation;drain();assert(resets==1&&pending);
 assert(state.lit&&state.fuel==3210);
}
'''
with tempfile.TemporaryDirectory() as tt:
 f=pathlib.Path(tt)/'mount.cpp'; f.write_text(code)
 exe=f.with_suffix('')
 subprocess.run(['g++','-std=c++20','-Wall','-Wextra','-I'+str(p/'Source'),str(f),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
print('PASS: actual Apply coalesces selections, verifies worn clone after settle, defers paused/unsafe, and bounds reset without changing lit/fuel')
