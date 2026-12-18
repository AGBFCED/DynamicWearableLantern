#include "TorchGraph.h"
#include <cassert>
#include <string>
#include <vector>
#include <iostream>
using namespace dwl;
struct Mock {
 int type=0,writes=0;
 bool readable=true,writable=true,accept=true;
 std::vector<std::string> calls;
 bool read(int& i){i=type;return readable;}
 bool write(int i){if(!writable)return false;++writes;type=i;return true;}
 bool send(const char* name){calls.emplace_back(name);return accept;}
};
int main(){
 using enum TorchStance;
 for(auto stance:{Lowered,Weapon,Magic}){
  Mock g;TorchGraph t;
  assert(t.update(g,true,false,stance,1,100)&&g.type==11);
  assert(g.calls.back()==(stance==Lowered?"torchEquip":"torchForceEquip"));
  for(int i=101;i<3000;++i)assert(t.update(g,true,false,stance,1,i));
  assert(g.calls.size()==1&&g.writes==1);
  assert(t.update(g,true,false,stance,2,3000)&&g.calls.size()==2);
  assert(!t.update(g,false,false,stance,2,3100)&&g.type==0&&!t.owned);
  assert(g.calls.back()==(stance==Weapon?"WeapSoloEquip":stance==Magic?"Magic_Solo_Equip":"torchUnequip"));
  assert(!t.update(g,false,false,stance,2,3200)&&g.writes==2);
 }
 Mock g;TorchGraph t;
 g.accept=false;
 assert(!t.update(g,true,false,Weapon,1,0)&&g.type==0);
 assert(!t.update(g,true,false,Weapon,1,500)&&g.writes==2);
 g.accept=true;
 assert(t.update(g,true,false,Weapon,1,660));
 assert(t.update(g,true,false,Lowered,1,700)&&g.calls.back()=="torchEquip");
 assert(t.update(g,true,false,Magic,1,710)&&g.calls.back()=="torchForceEquip");
 g.type=0;
 assert(!t.update(g,true,false,Magic,1,720)&&g.type==0);
 assert(t.update(g,true,false,Magic,1,1000)&&g.type==11);
 g.type=10;
 assert(!t.update(g,false,true,Lowered,1,1010)&&g.type==10);
 for(int type:{10,11,3,7}){
  Mock other;other.type=type;
  assert(!t.update(other,true,false,Weapon,1,2000));
  assert(!t.update(other,false,false,Lowered,1,2100));
  assert(other.writes==0&&other.calls.empty());
 }
 Mock broken;
 assert(!t.update(broken,true,false,Lowered,0,3000));
 broken.readable=false;
 assert(!t.update(broken,true,false,Lowered,1,3000));
 broken.readable=true;broken.writable=false;
 assert(!t.update(broken,true,false,Lowered,1,3100));
 assert(broken.calls.empty());
 std::cout<<"Torch graph OK: stance transitions, ownership, retries, cleanup\n";
}
