#pragma once
#include "State.h"
#include "Language.h"
#include <algorithm>
#include <cstdio>
#include <string>

namespace dwl::menu {
// Draw from one snapshot. Engine work and settings writes stay outside the UI.
struct Panel {
 Binding listening=Binding::None;
 bool canCapture=false,collision=false,preview=false;
 int sample=0;
 bool cancel=false,refill=false,reload=false,reset=false;
 Binding start=Binding::None;
};
struct KeyRow {
 Binding action;
 const char* change;
 const char* name;
 int value;
};
template<class Label,class CustomStatus>
void Draw(Settings& s,std::uint32_t fuel,Panel& panel,Label keyName,CustomStatus customStatus){
 using namespace ImGuiMCP;
 const float em=std::max(1.f,GetFontSize());
 const float available=std::max(1.f,GetContentRegionAvail().x);
 const float field=std::min(available*.56f,17.f*em);
 const auto section=[](const char* title){Spacing();SeparatorText(title);Spacing();};
 const auto width=[&](){SetNextItemWidth(field);};

 section(Localize("Shortcuts","단축키"));
 const KeyRow rows[]={
  {Binding::Light,Localize("Change on/off key","랜턴 점등, 소등 키 변경"),Localize("On/off","점등, 소등"),s.hotkey},
  {Binding::Transfer,Localize("Change hand/belt key","랜턴 손, 허리 전환 키 변경"),Localize("Hand, belt","손, 허리 전환"),s.transferKey},
  {Binding::Refill,Localize("Change refill key","기름 보충 키 변경"),Localize("Refill","기름 보충"),s.refillKey}
 };
 const int count=s.autoRefill?2:3;
 float caption=0.f,slot=6.f*em;
 for(int i=0;i<count;++i){
  caption=std::max(caption,CalcTextSize(rows[i].change).x+em*1.5f);
  slot=std::max(slot,CalcTextSize(keyName(rows[i].value).c_str()).x+em);
 }
 const bool inlineKeys=available>=caption+slot+em;
 for(int i=0;i<count;++i){
  const auto& row=rows[i];
  PushID(static_cast<int>(row.action));
  const bool waiting=panel.listening==row.action;
  BeginDisabled(!panel.canCapture);
  const bool change=Button(row.change,ImVec2(std::min(available,caption),0));
  if(inlineKeys)SameLine(0,em*.5f);
  // A blank caption remains a clickable slot with its own stable ImGui ID.
  std::string value=waiting?Localize("Press a key","입력 대기"):keyName(row.value);
  value+="###key_slot";
  const bool slotPressed=Button(value.c_str(),ImVec2(std::min(available,slot),0));
  EndDisabled();
  if(change||slotPressed){panel.start=row.action;panel.collision=false;}
  if(waiting){
   if(Button(Localize("Cancel","취소")))panel.cancel=true;
   if(available>em*21.f)SameLine();
   TextUnformatted(Localize("Esc clears this shortcut.","Esc를 누르면 이 키 지정이 해제됩니다."));
  }
  PopID();
 }
 if(panel.listening==Binding::None&&TreeNode(Localize("Advanced key codes","고급 설정  (DX 코드)"))){
  for(int i=0;i<count;++i){
   const auto& row=rows[i];int code=row.value;
   SetNextItemWidth(5.f*em);
   if(InputInt(row.name,&code,0,0,ImGuiInputTextFlags_EnterReturnsTrue))
    panel.collision=!BindKey(s,row.action,code);
  }
  TreePop();
 }
 if(panel.collision)TextUnformatted(Localize("Choose a different key (DX 2-255).","다른 기능과 겹치지 않는 키를 선택하세요."));

 section(Localize("Lantern oil","기름 관리"));
 char meter[48];
 std::snprintf(meter,sizeof(meter),Localize("Oil remaining  %u%%","남은 기름  %u%%"),FuelPercent(fuel,s));
 ProgressBar(static_cast<float>(fuel)/Capacity(s),ImVec2(field,0),meter);
 if(available-field>=em*10)SameLine();
 if(Button(Localize("Refill with one oil","기름 1개 보충")))panel.refill=true;
 width();SliderInt(Localize("Burn time (min)","사용 시간 (분)"),&s.burnMinutes,1,180);
 Checkbox(Localize("Refill automatically when empty","기름이 떨어지면 자동 보충"),&s.autoRefill);
 if(s.autoRefill&&panel.listening==Binding::Refill)panel.cancel=true;

 section(Localize("Position and light","착용 위치와 조명"));
 const char* mount[]={Localize("Back right","오른쪽 뒤"),Localize("Front right","오른쪽 앞"),Localize("Front left","왼쪽 앞")};
 width();Combo(Localize("Belt position","허리 위치"),&s.position,mount,3);
 width();SliderInt(Localize("Light range","조명 범위"),&s.lightRadius,100,700);
 width();SliderInt(Localize("Brightness","밝기"),&s.lightBrightness,25,250,"%d%%");

 section(Localize("HUD display","HUD 표시"));
 const char* modes[]={Localize("Always","항상 표시"),Localize("On events","상태 변경 시"),Localize("Hidden","숨김"),Localize("While lit","점등 중")};
 width();Combo(Localize("Visibility","표시 방식"),&s.hudMode,modes,4);
 if(s.hudMode==EventOnly||s.hudMode==WhileLit){
  width();SliderInt(s.hudMode==EventOnly?Localize("Display time (s)","표시 시간 (초)"):Localize("Fade time (s)","소등 후 표시 (초)"),&s.hudSeconds,1,30);
 }
 const char* styles[]={Localize("Vanilla","바닐라"),Localize("Nordic","노르딕"),Localize("Custom","커스텀")};
 width();if(Combo(Localize("Style","스타일"),&s.hudStyle,styles,3)){panel.preview=true;panel.sample=0;}
 if(s.hudStyle==CustomHud){
  customStatus();
  if(Button(Localize("Reload HUD.ini","HUD.ini 다시 읽기"))){panel.reload=true;panel.preview=true;}
  if(available>22.f*em)SameLine();
  if(Button(Localize("Cycle preview","미리보기 전환"))){panel.sample=(panel.sample+1)%4;panel.preview=true;}
  if(available>25.f*em)SameLine();
  const char* samples[]={Localize("Live","현재 상태"),"ON 75%","OFF 50%","ON 15%"};
  TextUnformatted(samples[std::clamp(panel.sample,0,3)]);
 }else panel.sample=0;
 if(Checkbox(Localize("Show title and light state","이름과 점등 상태 표시"),&s.hudLabel))panel.preview=true;
 if(Checkbox(Localize("Show oil percentage","기름 잔량 표시 (%)"),&s.hudPercent))panel.preview=true;

 section(Localize("HUD position and size","HUD 위치와 크기"));
 Checkbox(Localize("Preview HUD","HUD 미리보기"),&panel.preview);
 const auto adjust=[&](const char* label,int& value,int lo,int hi){
  width();if(SliderInt(label,&value,lo,hi,"%d%%"))panel.preview=true;
 };
 adjust(Localize("Horizontal","가로 위치"),s.hudX,0,100);
 adjust(Localize("Vertical","세로 위치"),s.hudY,0,100);
 adjust(Localize("Scale","전체 크기"),s.hudScale,25,200);
 if(s.hudStyle!=CustomHud){
  adjust(Localize("Gauge length","게이지 길이"),s.hudLength,30,250);
  adjust(Localize("Gauge height","게이지 높이"),s.hudHeight,25,300);
  if(Button(Localize("Reset gauge size","게이지 크기 초기화"))){s.hudLength=s.hudHeight=100;panel.preview=true;}
 }
 Spacing();Separator();Spacing();
 if(Button(Localize("Restore all defaults","전체 설정 초기화"))){
  s=Settings{};panel.cancel=true;panel.reset=true;panel.collision=false;panel.preview=false;panel.sample=0;
 }
}
}
