# CommonLibSSE-NG 3.5.3 supports pre/post-629 AE through offset-based
# accessors. DWL also uses Actor's inherited interfaces. Materialize the
# 1170 layout so their compiler-generated this adjustments agree with them.
foreach(header E/ExtraDataList T/TESObjectREFR A/Actor)
 set(source "${lib}/include/RE/${header}.h")
 set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source}")
 file(READ "${source}" contents)
 if(header STREQUAL "E/ExtraDataList")
  # The virtual destructor on newer runtimes adds a vptr. These objects
  # belong to the engine. Reserve space without introducing a local vtable.
  string(REPLACE "#ifndef ENABLE_SKYRIM_AE\n\t\t~BaseExtraList();"
                 "#ifdef ENABLE_SKYRIM_AE\n\t\tstd::uint64_t runtimeStorage[3];\n#else\n\t\t~BaseExtraList();" contents "${contents}")
  string(REPLACE "#ifndef ENABLE_SKYRIM_AE\n\t\tmutable BSReadWriteLock" "#if 1\n\t\tmutable BSReadWriteLock" contents "${contents}")
 else()
  string(REPLACE "#ifndef ENABLE_SKYRIM_AE\n\t\tRUNTIME_DATA_CONTENT\n#endif" "\t\tRUNTIME_DATA_CONTENT" contents "${contents}")
 endif()
 file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/ae1170/RE/${header}.h" CONTENT "@contents@" @ONLY)
endforeach()
