cmake_minimum_required(VERSION 3.22)
# Compatibility entry point. The root build compiles CommonLib for the selected runtime.
set(VCPKG_MANIFEST_MODE OFF CACHE BOOL "DWL builds CommonLib directly" FORCE)
project(DWLSource LANGUAGES CXX)
add_subdirectory(.. DWL-root)
