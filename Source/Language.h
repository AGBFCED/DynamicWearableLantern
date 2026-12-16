#pragma once
namespace dwl {
inline bool koreanUi=false;
inline const char* Localize(const char* english,const char* korean){return koreanUi?korean:english;}
}
