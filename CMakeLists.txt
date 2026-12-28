cmake_minimum_required(VERSION 3.25)
project(sceptre VERSION 0.1.0 LANGUAGES CXX)

add_library(sceptre INTERFACE)
add_library(sceptre::sceptre ALIAS sceptre)
target_include_directories(sceptre INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_compile_features(sceptre INTERFACE cxx_std_23)

option(SCEPTRE_BUILD_TESTS "Build sceptre unit tests" ON)
if(SCEPTRE_BUILD_TESTS)
    enable_testing()
    add_executable(sceptre_tests tests/test.cpp)
    target_link_libraries(sceptre_tests PRIVATE sceptre::sceptre)
    target_compile_options(sceptre_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME sceptre_tests COMMAND sceptre_tests)
endif()
