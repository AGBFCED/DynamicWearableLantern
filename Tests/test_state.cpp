#include "State.h"
#include <cassert>
#include <set>
#include <string>
#include <iostream>
int main(){
 using namespace dwl;Session s;assert(!s.lit&&s.config.position==0);
 assert(!s.Toggle(false)&&!s.lit);assert(s.Toggle(true)&&s.lit);
 s.Change({2,46});assert(s.lit&&s.config.position==2&&s.config.hotkey==46);
 assert(std::string(s.Path()).find("FrontLeft_ON")!=std::string::npos);
 s.Toggle(true);assert(!s.lit&&std::string(s.Path()).find("FrontLeft_OFF")!=std::string::npos);
 s.Load({1,40});assert(!s.lit&&s.config.position==1&&s.config.hotkey==40);
 s.Change({-1,0});assert(s.config.position==0&&s.config.hotkey==38);
 std::set<std::string> pathsFound;for(int p=0;p<3;++p){s.Change({p,38});s.lit=false;pathsFound.insert(s.Path());s.lit=true;pathsFound.insert(s.Path());}assert(pathsFound.size()==6);
 Capture c;c.Begin();assert(!c.Feed(40,false,true)&&c.armed);assert(!c.Feed(40,true,false)&&c.armed);assert(c.Feed(1,true,true)&&c.Take()==-1&&!c.armed);
 c.Begin();assert(c.Feed(45,true,true)&&c.Take()==45&&c.Take()==-1);c.Begin();c.Cancel();assert(!c.armed&&!c.Feed(50,true,true));
 std::cout<<"PASS: default OFF, equipped-only toggle, preserve state on position change, session reset, invalid config, six paths, key capture/cancel.\n";
}
