#pragma once
#include <algorithm>
#include <cmath>
namespace dwl {
inline float FlameFlickerFactor(double seconds) noexcept {
 if(!std::isfinite(seconds))return 1.f;
 constexpr double tau=6.28318530717958647692;
 const double a=std::sin(tau*.70*seconds+.35*std::sin(tau*.13*seconds));
 const double b=std::sin(tau*1.11*seconds+.95+.28*std::sin(tau*.31*seconds));
 const double c=std::sin(tau*1.83*seconds+2.23);
 return std::clamp(static_cast<float>(1.+.055*a+.028*b+.012*c),.905f,1.095f);
}
}
