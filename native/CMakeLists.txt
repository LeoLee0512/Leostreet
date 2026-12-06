cmake_minimum_required(VERSION 3.20)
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
