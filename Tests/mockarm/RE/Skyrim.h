#pragma once
#include <string>
#include <cstdint>
namespace RE {
using BSFixedString=std::string;
inline std::uintptr_t VTABLE_NiNode[1]{};
struct NiUpdateData{};
struct NiNode;
struct NiAVObject{
 virtual NiAVObject* GetObjectByName(const BSFixedString&){return nullptr;}
 virtual NiNode* AsNode(){return nullptr;}
};
struct NiMatrix3{float entry[3][3]{{1,0,0},{0,1,0},{0,0,1}};};
struct NiNode:NiAVObject{
 struct{NiMatrix3 rotate;} local;
 NiNode* AsNode() override{return this;}
};
}
