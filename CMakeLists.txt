cmake_minimum_required(VERSION 3.14)
project(my_vector LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(my_vector INTERFACE)
target_include_directories(my_vector INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)

option(BUILD_TESTING "Build tests" ON)

if(BUILD_TESTING)
  include(CTest)
  set(CTEST_OUTPUT_ON_FAILURE ON)
  include(FetchContent)
  FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v2.13.10
  )
  FetchContent_Populate(Catch2)

  set(CATCH2_SINGLE_INCLUDE_DIR ${catch2_SOURCE_DIR}/single_include)

  add_executable(tests tests/main.cpp)
  target_link_libraries(tests PRIVATE my_vector)
  target_include_directories(tests PRIVATE ${CATCH2_SINGLE_INCLUDE_DIR})

  include(${catch2_SOURCE_DIR}/contrib/Catch.cmake)
  catch_discover_tests(tests)
endif()
