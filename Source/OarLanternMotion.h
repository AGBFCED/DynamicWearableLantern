#pragma once

#include <array>
#include <cstdint>

namespace dwl {
enum class MotionVerb : int { Equip=0, Ignite=1, Snuff=2 };
inline constexpr char kHostIdle[]="OffsetCarryBucketStart";
inline constexpr char kHostStop[]="OffsetStop";
inline constexpr std::uint32_t kOarSelectorLocal=0x811;
inline constexpr std::array<const wchar_t*,9> kOarFolders{{
 L"01_BackRight_Equip", L"02_BackRight_On", L"03_BackRight_Off",
 L"04_FrontRight_Equip",L"05_FrontRight_On",L"06_FrontRight_Off",
 L"07_FrontLeft_Equip", L"08_FrontLeft_On", L"09_FrontLeft_Off"
}};
constexpr int OarMotionID(int position,MotionVerb verb){
 return position>=0&&position<3 ? 1+position*3+static_cast<int>(verb) : 0;
}
constexpr bool NeedsHostStop(bool exitObserved){return !exitObserved;}
constexpr std::int64_t MotionLeaseMs(MotionVerb verb){
 return verb==MotionVerb::Equip?1165:verb==MotionVerb::Ignite?1065:1000;
}
}
