# CMAKE_USER_MAKE_RULES_OVERRIDE of the top-level CMakeLists.txt: CMake adds
# none of its own MSVC settings. Every compile takes exactly its unit's
# profile (heroes4_compile in cmake/heroes4.cmake) and every link exactly its
# project's options, as the .dsp files beside the sources hold them: no
# default flags or libraries, no /MD runtime selection, no /machine, no
# subsystem other than the project's own. CMake's default /MD would mix
# different heaps in a single program.

foreach(_homm4_lang C CXX RC)
  set(CMAKE_${_homm4_lang}_FLAGS_INIT "")
  foreach(_homm4_config DEBUG RELEASE MINSIZEREL RELWITHDEBINFO)
    set(CMAKE_${_homm4_lang}_FLAGS_${_homm4_config}_INIT "")
  endforeach()
  set(CMAKE_${_homm4_lang}_STANDARD_LIBRARIES_INIT "")
  set(CMAKE_${_homm4_lang}_CREATE_WIN32_EXE "")
  set(CMAKE_${_homm4_lang}_CREATE_CONSOLE_EXE "")
endforeach()
foreach(_homm4_kind EXE SHARED MODULE STATIC)
  set(CMAKE_${_homm4_kind}_LINKER_FLAGS_INIT "")
  foreach(_homm4_config DEBUG RELEASE MINSIZEREL RELWITHDEBINFO)
    set(CMAKE_${_homm4_kind}_LINKER_FLAGS_${_homm4_config}_INIT "")
  endforeach()
endforeach()
set(CMAKE_MSVC_RUNTIME_LIBRARY_DEFAULT "")
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT_DEFAULT "")
