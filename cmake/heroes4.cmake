# The two kinds of code in the build, and the options of each.

# heroes4_game(<target>): the game's own sources. The options keep what the game assumes of Visual C++ 6.0 for x86:
#   -fsigned-char                       char is signed
#   -fwrapv                             signed overflow wraps
#   -fno-strict-aliasing                any pointer may point to any object
#   -fno-delete-null-pointer-checks     a member function may be called on no object and ask whether `this` is null
#   -ffp-eval-method=double             float expressions are computed as double, as on the x87 at 53 bits,
#   -ffp-contract=off                   and no multiplication is fused with an addition
#   -fno-strict-return                  a function that ends without a return, after a switch over all the values it
#                                       knows, returns something and does not run on into the next function
#   -ftrivial-auto-var-init=zero        a local that is read before it is set is zero in every run
#   -fno-operator-names                 `and`, `or` and `not` are names of functions of the game
#   no fortify, no stack protector      the game was built without them, and they stop the program where a reader of
#                                       the original writes past a buffer into the next field
function(heroes4_game target)
  target_include_directories(${target} PRIVATE
    "${PROJECT_SOURCE_DIR}/include/game"
    "${PROJECT_SOURCE_DIR}/include"
    "${PROJECT_SOURCE_DIR}/vendor/zlib-1.1.3")
  target_compile_definitions(${target} PRIVATE NDEBUG)
  target_compile_options(${target} PRIVATE
    -fsigned-char -fwrapv -fno-strict-aliasing -fno-delete-null-pointer-checks
    -ffp-eval-method=double -ffp-contract=off
    -fno-strict-return -ftrivial-auto-var-init=zero -fno-operator-names
    -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0 -fno-stack-protector
    ${HOMM4_PLATFORM_CXX})
  target_link_libraries(${target} PRIVATE platform zlib)
endfunction()

# heroes4_port(<target>): code written for the port, the platform library and the tests. char is signed there too,
# as in the game.
function(heroes4_port target)
  target_include_directories(${target} PRIVATE "${PROJECT_SOURCE_DIR}/include")
  # For "fixed_ints.h" alone, the names of the sized integers, which both sides use. Only a name in quotes is looked
  # for there: the game has headers with the names of the system's, such as signal.h.
  target_compile_options(${target} PRIVATE "SHELL:-iquote \"${PROJECT_SOURCE_DIR}/include/game\"")
  target_compile_options(${target} PRIVATE -fsigned-char -Wall -Wextra -Wpedantic -Wshadow ${HOMM4_PLATFORM_CXX})
  if(HOMM4_WARNINGS_AS_ERRORS)
    target_compile_options(${target} PRIVATE -Werror)
  endif()
endfunction()

# heroes4_sources(<target> SOURCES <file>...): the game's sources in the order in which the original was linked,
# which is the order in which their global objects are made.
function(heroes4_sources target keyword)
  target_sources(${target} PRIVATE ${ARGN})
endfunction()
