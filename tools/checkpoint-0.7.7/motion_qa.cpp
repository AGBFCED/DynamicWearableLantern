#include "LanternCue.h"
#include "HeldPoseMath.h"
#include <cassert>
#include <iostream>
using namespace dwl;using namespace heldpose;
int main(){
 Settings s;
 auto o=[&](int mode,bool lit,int event,int off,bool worn=true,bool active=true){s.hudMode=mode;return FuelHudOpacity(s,worn,active,lit,event,off);};
 assert(o(WhileLit,true,0,0)==1.f&&o(WhileLit,false,2000,0)==0.f);
 assert(o(WhileLit,false,0,1700)==1.f&&o(WhileLit,false,0,850)==.5f&&o(WhileLit,false,0,0)==0.f);
 assert(o(EventOnly,false,0,850)==.5f&&o(EventOnly,false,0,0)==0.f&&o(EventOnly,true,340,0)==.5f);
 assert(o(EventOnly,true,681,-1)==1.f&&o(EventOnly,false,340,0)==.5f);
 assert(o(Always,false,0,0)==1.f&&o(Always,false,1000,850)==1.f&&o(Off,true,1000,850)==0.f);
 assert(o(WhileLit,false,0,1700,false)==0.f&&o(EventOnly,false,1000,850,true,false)==0.f);
 for(int ms=1;ms<=1700;ms++)assert(ManualHudOffOpacity(ms)>=ManualHudOffOpacity(ms-1));
 assert(SwitchEnvelope(0)==0&&SwitchEnvelope(1)==0&&SwitchEnvelope(.45f)==1);
 assert(SwitchEnvelope(.001f)<1e-5f&&SwitchEnvelope(.999f)<1e-5f);
 float jump=0.f;
 for(bool snuff:{false,true})for(float a:{16.f,20.f,24.f})for(float b:{16.f,20.f,24.f}){
  const V s{14,0,0},l{-14,0,0},f{-25,24,-17};
  V prev{};for(int i=0;i<=1000;i++){
   const auto r=FrontRoute(s,l,f,a,b,i*.001f,snuff);const auto e=s+r.bones.upper,w=e+r.bones.lower;
   assert(ClearTorso(s,e,r.side,r.front)&&ClearTorso(e,w,r.side,r.front));
   if(i)jump=std::max(jump,Len(w-prev));
   prev=w;
  }
 }
 assert(jump<.4f);
 std::cout<<"PASS 1700 fade steps plus 18018 transition samples; max wrist step "<<jump<<" units\n";
}
