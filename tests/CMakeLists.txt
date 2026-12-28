add_executable(tyme_tests tyme_tests.cpp)
target_link_libraries(tyme_tests PRIVATE tyme)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(tyme_tests PRIVATE -Wall -Wextra)
endif()

add_test(NAME tyme_tests COMMAND tyme_tests)

add_executable(tyme_time_tests time_tests.cpp)
target_link_libraries(tyme_time_tests PRIVATE tyme)

add_executable(tyme_abi_tests abi_tests.cpp)
target_link_libraries(tyme_abi_tests PRIVATE tyme)

add_executable(tyme_local_time_tests local_time_tests.cpp)
target_link_libraries(tyme_local_time_tests PRIVATE tyme)

add_executable(tyme_tzif_tests tzif_tests.cpp)
target_link_libraries(tyme_tzif_tests PRIVATE tyme)

add_executable(tyme_sidereal_tests sidereal_tests.cpp)
target_link_libraries(tyme_sidereal_tests PRIVATE tyme)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(tyme_time_tests PRIVATE -Wall -Wextra)
    target_compile_options(tyme_abi_tests PRIVATE -Wall -Wextra)
    target_compile_options(tyme_local_time_tests PRIVATE -Wall -Wextra)
    target_compile_options(tyme_tzif_tests PRIVATE -Wall -Wextra)
    target_compile_options(tyme_sidereal_tests PRIVATE -Wall -Wextra)
endif()

add_test(NAME tyme_time_tests COMMAND tyme_time_tests)
add_test(NAME tyme_abi_tests COMMAND tyme_abi_tests)
add_test(NAME tyme_local_time_tests COMMAND tyme_local_time_tests)
add_test(NAME tyme_tzif_tests COMMAND tyme_tzif_tests)
add_test(NAME tyme_sidereal_tests COMMAND tyme_sidereal_tests)
