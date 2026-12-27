cmake_minimum_required(VERSION 3.25)
project(tyme4cpp VERSION 1.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)
include(CTest)

include(tyme/sources.cmake)
add_library(tyme STATIC ${TYME_SOURCES})
add_library(tyme::tyme ALIAS tyme)
target_include_directories(tyme PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_compile_features(tyme PUBLIC cxx_std_26)
target_compile_definitions(tyme PRIVATE BUILDING_TYME_DLL)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(tyme PRIVATE -Wall -Wextra -fno-math-errno)
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

install(TARGETS tyme EXPORT tymeTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY tyme/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/tyme
    FILES_MATCHING PATTERN "*.h")
install(EXPORT tymeTargets
    FILE tymeTargets.cmake
    NAMESPACE tyme::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/tyme)

include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/tymeConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)
configure_package_config_file(
    cmake/tymeConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/tymeConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/tyme)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/tymeConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/tymeConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/tyme)
install(FILES
    LICENSE
    NOTICE.md
    licenses/erfa-BSD-3-Clause.txt
    licenses/CC-BY-4.0.txt
    DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/tyme)
