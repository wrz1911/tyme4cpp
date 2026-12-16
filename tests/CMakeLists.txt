add_executable(tyme_tests tyme_tests.cpp)
target_link_libraries(tyme_tests PRIVATE tyme)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(tyme_tests PRIVATE -Wall -Wextra)
endif()

add_test(NAME tyme_tests COMMAND tyme_tests)
