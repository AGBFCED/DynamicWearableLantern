cmake_minimum_required(VERSION 3.22)
project(DWL VERSION 0.8.1.7 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(CommonLibSSE CONFIG REQUIRED)
set(SMF_HEADER_DIR "" CACHE PATH "Folder containing official SKSEMenuFramework.h")
if(NOT EXISTS "${SMF_HEADER_DIR}/SKSEMenuFramework.h")
 message(FATAL_ERROR "Set SMF_HEADER_DIR to the official API header directory")
endif()
add_commonlibsse_plugin(DWL SOURCES Plugin.cpp)
target_include_directories(DWL PRIVATE "${SMF_HEADER_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_definitions(DWL PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)

# CommonLibSSE-NG 3.5.3 emits unqualified "..."sv literals in __DWLPlugin.cpp.
# Force-include a target-local PCH in both plugin sources and that generated TU.
set(DWL_PCH "${CMAKE_CURRENT_BINARY_DIR}/DWLCommonLibPCH.h")
file(CONFIGURE OUTPUT "${DWL_PCH}" CONTENT [=[
#pragma once
#include <SKSE/Impl/PCH.h>
#include <string_view>
using std::literals::string_view_literals::operator""sv;
]=] @ONLY)
target_precompile_headers(DWL PRIVATE "${DWL_PCH}")



if(MSVC)
 target_compile_options(DWL PRIVATE /utf-8 /bigobj)
endif()
