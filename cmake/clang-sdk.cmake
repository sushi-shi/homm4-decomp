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
# Visual C++ 6.0 compiled what the code says, and the game relies on that in places. Clang would use what the language
# leaves open to build something else, so it gets the same assumptions:
#   -fno-delete-null-pointer-checks  a member function can be called for a null pointer, and a test of `this` or of a
#                                    pointer that was used before stays
#   -fwrapv                          a sum or product of ints that overflows wraps round
#   -fno-strict-return               a function that ends without `return` gives back what the register holds, and
#                                    everything in front of that end is done
#   -ftrivial-auto-var-init=zero     a local variable that is read before it is set is 0. Visual C++ 6.0 read what the
#                                    stack or the register held; Clang would be free to drop the code that reads it
# clang-cl already has two more by itself: pointers of different types may name the same memory
# (-fno-strict-aliasing), and an enum can hold every number of its size (no -fstrict-enums).
add_compile_options(/clang:-fno-delete-null-pointer-checks /clang:-fwrapv /clang:-fno-strict-return
                    /clang:-ftrivial-auto-var-init=zero)
# The original computes on the x87 with 53 bits: a float expression is worked out in double and rounded only when it is
# stored. /arch:IA32 makes Clang do the same; with SSE2, its default, half of the kinds of expression that the game has
# give other last bits (measured on 3000 values each, against Visual C++ 6.0).
add_compile_options(/arch:IA32)
# Extensions of Visual C++ that the whole source uses and that change nothing: an enum is named before it is defined.
add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:-Wno-microsoft-enum-forward-reference>")
add_link_options("/LIBPATH:${HOMM4_SDK}/lib")
add_library(Win32Runtime OBJECT src/game/clang_vc6.cpp)
target_compile_options(Win32Runtime PRIVATE /O2 /MT)
