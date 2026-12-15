#pragma once
#include <cstdint>
namespace REL {
template<class T> struct Relocation{
 std::uintptr_t a;
 auto address(){return a;}
 template<class U> void write_vfunc(unsigned,U){}
};
}
