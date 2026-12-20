#define NOMINMAX
#include <windows.h>
#include <cassert>
#include <filesystem>
#include <string>
#include <vector>
#include <iostream>
#include "State.h"
namespace ImGuiMCP {
struct ImVec2 {float x=0,y=0;};
constexpr int ImGuiInputTextFlags_EnterReturnsTrue=1;
static float width=640;
static int id=0;
static bool disabled=false,advanced=false;
static std::string click,seen;
static std::vector<std::string> headers;
float GetFontSize(){return 18;}
ImVec2 GetContentRegionAvail(){return {width,800};}
ImVec2 CalcTextSize(const char* t){return {float(std::string(t).size()*7),18};}
void PushID(int v){id=v;}
void PopID(){id=0;}
void BeginDisabled(bool b){disabled=b;}
void EndDisabled(){disabled=false;}
void Separator(){}
void Spacing(){}
void SeparatorText(const char* label){headers.emplace_back(label);}
void SameLine(float=0,float=-1){}
void SetNextItemWidth(float w){assert(w<=width);}
void TextUnformatted(const char* s){seen+=s;}
bool Button(const char* label,ImVec2 v={}){
 assert(v.x<=width);seen+=label;
 return !disabled&&!click.empty()&&label==click;
}
bool TreeNode(const char*){return advanced;}
void TreePop(){}
bool InputInt(const char* s,int*,int,int,int){seen+="DX";seen+=s;return false;}
bool SliderInt(const char*,int*,int,int,const char* =nullptr){return false;}
bool Checkbox(const char*,bool*){return false;}
bool Combo(const char*,int* p,const char* const[],int n){assert(*p>=0&&*p<n);return false;}
void ProgressBar(float x,ImVec2,const char*){assert(x>=0&&x<=1);}
}
#include "MenuLayout.h"
using namespace dwl;
using namespace ImGuiMCP;
static void draw(Settings& s,menu::Panel& panel){
 seen.clear();headers.clear();
 menu::Draw(s,1000,panel,[](int code){return code?std::to_string(code):std::string{};},[]{});
 assert(headers.size()==5&&seen.find("OAR")==std::string::npos&&seen.find("↔")==std::string::npos);
}
int main(){
 koreanUi=true;
 Settings s;s.autoRefill=false;
 Capture cap;
 const Binding actions[]={Binding::Light,Binding::Transfer,Binding::Refill};
 const char* labels[]={"랜턴 점등, 소등 키 변경","랜턴 손, 허리 전환 키 변경","기름 보충 키 변경"};
 assert(!cap.Feed(1,true,true));
 for(int i=0;i<3;++i){
  menu::Panel p;p.canCapture=true;click=labels[i];draw(s,p);
  assert(p.start==actions[i]&&seen.find("해제")==std::string::npos);
  cap.Begin();p.listening=p.start;click="취소";draw(s,p);
  assert(p.cancel&&seen.find("Esc")!=std::string::npos);
  cap.Cancel();assert(!cap.Feed(1,true,true)&&cap.Take()==-1);
  cap.Begin();
  assert(!cap.Feed(1,false,true)&&!cap.Feed(1,true,false));
  assert(cap.Feed(1,true,true)&&!cap.armed);
  int value=cap.Take();assert(value==0&&BindKey(s,actions[i],value));
  assert(!cap.Feed(1,true,true)&&cap.Take()==-1);
  assert(s.hotkey==0&&s.transferKey==(i>=1?0:37)&&s.refillKey==(i>=2?0:27));
  assert(Normalize(s)==s);
 }
 for(int code=0;code<256;++code)assert(KeyAction(s,code)==Binding::None);
 // The same Win32 profile format used in the game. Test only in build-tests.
 auto path=std::filesystem::absolute("build-tests/menu-unbound-test.ini");
 std::wstring section;
 auto write=[&](const wchar_t* name,int v){section+=name;section+=L'=';section+=std::to_wstring(v);section+=L'\0';};
 write(L"Hotkey",s.hotkey);write(L"TransferKey",s.transferKey);write(L"RefillKey",s.refillKey);section+=L'\0';
 assert(WritePrivateProfileSectionW(L"Runtime",section.c_str(),path.c_str()));
 Settings saved;saved.autoRefill=false;
 saved.hotkey=GetPrivateProfileIntW(L"Runtime",L"Hotkey",38,path.c_str());
 saved.transferKey=GetPrivateProfileIntW(L"Runtime",L"TransferKey",37,path.c_str());
 saved.refillKey=GetPrivateProfileIntW(L"Runtime",L"RefillKey",27,path.c_str());
 assert(Normalize(saved)==s);
 for(auto a:actions){
  assert(BindKey(s,a,52)&&KeyAction(s,52)==a);
  assert(BindKey(s,a,0)&&KeyAction(s,52)==Binding::None);
 }
 assert(BindKey(s,Binding::Transfer,26));
 assert(!BindKey(s,Binding::Light,26)&&s.hotkey==0);
 for(bool ko:{true,false})for(bool automatic:{true,false})for(float w:{220.f,640.f})
 for(int style=0;style<3;++style)for(int mode=0;mode<4;++mode){
  width=w;koreanUi=ko;s.autoRefill=automatic;s.hudMode=mode;s.hudStyle=style;
  menu::Panel p;p.canCapture=true;click="";advanced=false;draw(s,p);
  assert((seen.find(ko?labels[2]:"Change refill key")!=std::string::npos)==!automatic);
  assert(seen.find("DX")==std::string::npos);
  advanced=true;draw(s,p);assert(seen.find("DX")!=std::string::npos);
 }
 std::cout<<"PASS Escape clears only an armed key, cancel, 3 blanks, Win32 INI, rebind and 96 menu states\n";
}
