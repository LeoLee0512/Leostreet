cmake_minimum_required(VERSION 3.20)

# The Cloud Agent image points /usr/bin/c++ at clang, and that clang does not
# search gcc's private libstdc++ directory. g++ links the same library.
# An explicit CXX= or -D CMAKE_CXX_COMPILER still wins.
if(NOT CMAKE_CXX_COMPILER AND NOT DEFINED ENV{CXX})
  find_program(_LEOSTREET_GPP NAMES g++ g++-13)
  if(_LEOSTREET_GPP)
    set(CMAKE_CXX_COMPILER "${_LEOSTREET_GPP}" CACHE FILEPATH "C++ compiler" FORCE)
  endif()
endif()

project(leostreet_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(leostreet_engine STATIC
  src/rng.cpp
  src/clock.cpp
  src/sandbox.cpp
  src/story.cpp
)
target_include_directories(leostreet_engine PUBLIC include)

add_executable(leostreet_engine_test tests/engine_test.cpp)
target_link_libraries(leostreet_engine_test PRIVATE leostreet_engine)

enable_testing()
add_test(NAME engine COMMAND leostreet_engine_test)
