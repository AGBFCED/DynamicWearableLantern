#pragma once
#include <RE/Skyrim.h>
#include <string_view>
namespace RE::BSModelDB{
struct DBTraits{struct ArgsType{};};
inline NiNode* a=nullptr,*s=nullptr;
inline BSResource::ErrorCode Demand(const char* path,NiPointer<NiNode>& out,const DBTraits::ArgsType&){
 out.reset(std::string_view(path).find("Anchor")!=std::string_view::npos?a:s);
 return out?BSResource::ErrorCode::kNone:BSResource::ErrorCode::kError;
}
}
