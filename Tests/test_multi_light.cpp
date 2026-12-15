#include "State.h"
#include <cassert>
#include <cmath>
#include <set>
#include <string>
int main(){
 using namespace dwl;
 Settings s{};
 s.lightRadius=520;s.lightBrightness=160;
 const auto capacity=Capacity(s);
 auto full=ComputeLightSettings(s,capacity);
 auto half=ComputeLightSettings(s,capacity/2);
 auto low=ComputeLightSettings(s,capacity/10);
 auto nearEmpty=ComputeLightSettings(s,capacity/100);
 assert(full.radius==520.0f&&std::abs(full.brightness-1.60f)<.001f);
 assert(half.brightness==full.brightness);
 assert(nearEmpty.brightness<low.brightness&&low.brightness<full.brightness);
 assert(low.radius==full.radius&&nearEmpty.radius==full.radius);
 for(unsigned fuel=1;fuel<capacity;fuel+=1000){
    assert(ComputeLightSettings(s,fuel).brightness<=ComputeLightSettings(s,fuel+1).brightness);
 }
 s.lightRadius=3000;s.lightBrightness=-20;
 auto clamp=ComputeLightSettings(s,capacity);assert(clamp.radius==700.0f&&clamp.brightness==.25f);
 std::set<std::string> paths;
 for(int kind=0;kind<2;++kind)for(int pos=0;pos<3;++pos)for(bool lit:{false,true}){
  const std::string p=ModelPath(kind,pos,lit);
  assert(paths.insert(p).second);
  assert((p.find("Nordic")!=std::string::npos)==(kind==1));
  assert((p.find("_ON")!=std::string::npos)==lit);
 }
 assert(paths.size()==12);
 for(int kind=0;kind<2;++kind)for(int pos=0;pos<3;++pos){
   assert(std::string(WornModelPath(kind,pos,kind,true))==ModelPath(kind,pos,true));
   assert(std::string(WornModelPath(kind,pos,1-kind,true))==ModelPath(kind,pos,false));
   assert(std::string(WornModelPath(kind,pos,-1,true))==ModelPath(kind,pos,false));
   assert(std::string(WornModelPath(kind,pos,kind,false))==ModelPath(kind,pos,false));
 }
}
