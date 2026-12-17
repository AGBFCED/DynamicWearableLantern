#include "HeldPoseMath.h"
#include "LanternCue.h"
#include <iostream>
#include <cassert>
using namespace dwl;
using namespace dwl::heldpose;
int main(){
 int samples=0;
 for(auto snuff:{true,false}){
  LanternCue cue;cue.begin(snuff?ActionCue::Snuff:ActionCue::Ignite,0);cue.marker=cue.waitForMarker=true;
  for(int ms=0;ms<=1100;++ms){
   if(cue.audioDue(ms))cue.markAudio(ms);
   assert(cue.ready(ms)==(ms>=(snuff?470:520)));
  }
  assert(cue.audioStarted==(snuff?310:350));
  for(float scale:{.72f,1.f,1.23f})for(float span:{24.f,30.f,36.f})for(float extra:{-4.f,0.f,4.f}){
   float a=18.8f*scale,b=17.6f*scale;
   V prev{},flame=V{-span+2.f,24.f+extra,-23.5f}*scale;
   float maxStep=0;
   for(int k=0;k<=500;++k){
    float t=k/500.f;
    if(k==0||k==500)assert(std::abs(WristTurn(t,snuff))+std::abs(CarryLift(t))+std::abs(SwitchEnvelope(t))<.0001f);
    auto route=FrontRoute({},V{-span,0,0}*scale,flame+V{0,0,2.5f*CarryLift(t)*scale},a,b,t,snuff);
    V elbow=route.bones.upper,wrist=elbow+route.bones.lower;
    assert(ClearTorso({},elbow,route.side,route.front)&&ClearTorso(elbow,wrist,route.side,route.front));
    assert(std::abs(Len(elbow)-a)<.0001f&&std::abs(Len(route.bones.lower)-b)<.0001f);
    if(k)maxStep=std::max(maxStep,Len(wrist-prev)/scale);
    if(k==260&&scale==1&&extra==0)std::cout<<"snuff="<<snuff<<" span="<<span<<" wrist="<<wrist.x<<","<<wrist.y<<","<<wrist.z<<"\n";
    prev=wrist;++samples;
   }
   assert(maxStep<.9f);
  }
 }
 for(float angle=-3.1f;angle<=3.1f;angle+=.03f){
  const auto parent=ToM(Q{0,0,std::sin(angle*.5f),std::cos(angle*.5f)});
  V palm{6,1,7},root{2,3,6};auto fit=FitCrown(root,parent,1.17f,.92f,palm,{.9f,.2f,0});
  assert(fit.valid);
  V socket=root+Apply(parent,(fit.translation+Apply(fit.rotation,V{4,.10f,2}*.92f))*1.17f);
  V bar=root+Apply(parent,(fit.translation+Apply(fit.rotation,V{4,3.4f,2}*.92f))*1.17f);
  assert(Len(bar-palm)<.0001f && Len(socket-palm+V{0,0,3.3f*.92f*1.17f})<.0001f);
 }
 std::cout<<"PASS "<<samples<<" IK samples, timing, torso clearance and grip transforms\n";
}
