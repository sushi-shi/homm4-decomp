# clang-cl supplies the C++17 language. Visual C++ 6.0 and the DirectX 8.0 SDK
# supply the headers and libraries, with the layouts of the standard library
# that the game's code assumes.
set(HOMM4_MSVC_DIR "$ENV{HOMM4_MSVC_DIR}" CACHE PATH "Visual C++ 6.0 SP5 (include, lib)")
set(HOMM4_DIRECTX_DIR "$ENV{HOMM4_DIRECTX_DIR}" CACHE PATH "The DirectX 8.0 SDK (include, lib)")
foreach(_homm4_folder "${HOMM4_MSVC_DIR}/include" "${HOMM4_DIRECTX_DIR}/include")
  if(NOT IS_DIRECTORY "${_homm4_folder}")
    message(FATAL_ERROR "There is no ${_homm4_folder}: pass -DHOMM4_MSVC_DIR=... and -DHOMM4_DIRECTX_DIR=...")
  endif()
endforeach()
find_program(HOMM4_LLVM_RC llvm-rc REQUIRED)
find_program(HOMM4_LLVM_AR llvm-ar REQUIRED)
find_program(HOMM4_LLVM_DLLTOOL llvm-dlltool REQUIRED)
set(HOMM4_SDK "${CMAKE_BINARY_DIR}/clang-vc6")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS tools/clang_vc6.py)
execute_process(
  COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tools/clang_vc6.py"
          --vc6 "${HOMM4_MSVC_DIR}" --directx "${HOMM4_DIRECTX_DIR}" --out "${HOMM4_SDK}"
          --llvm-ar "${HOMM4_LLVM_AR}" --llvm-dlltool "${HOMM4_LLVM_DLLTOOL}"
  COMMAND_ERROR_IS_FATAL ANY)

# The startup library of Visual C++ 6.0 contains more than one entry point.
# Select its WinMain object explicitly and supply the runtime entry points used by Clang.
set(CMAKE_CXX_LINK_EXECUTABLE
    "<CMAKE_LINKER> /nologo /machine:x86 /safeseh:no /out:<TARGET> <LINK_FLAGS> <OBJECTS> <LINK_LIBRARIES>")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# and, or and not are names of functions in the game, as Visual C++ 6.0 allows.
add_compile_options(
  /W3 -fms-compatibility-version=12.00 "/imsvc${HOMM4_SDK}/include"
  "$<$<COMPILE_LANGUAGE:CXX>:/EHsc;/Zc:wchar_t-;/Zc:sizedDealloc-;/Zc:threadSafeInit-;/clang:-fno-operator-names>")
add_link_options("/LIBPATH:${HOMM4_SDK}/lib")
add_library(Win32Runtime OBJECT src/game/clang_vc6.cpp)
target_compile_options(Win32Runtime PRIVATE /O2 /MT)
