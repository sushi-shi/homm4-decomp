# The few tests that guard a contract (docs/porting.md).

# What the platform promises without an installed game: the runtime's names, the random sequence.
add_executable(homm4_platform_tests platform.cpp)
target_link_libraries(homm4_platform_tests PRIVATE platform)
heroes4_port(homm4_platform_tests)
add_test(NAME platform COMMAND homm4_platform_tests)
