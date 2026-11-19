cmake_minimum_required(VERSION 3.13)
project(StackAllocatorBench CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(app main.cpp)

option(LEAK_TEST "Skip free() in StackArena to create a leak" OFF)
if(LEAK_TEST)
  target_compile_definitions(app PRIVATE LEAK_TEST)
endif()

if(MSVC)
  target_compile_definitions(app PRIVATE _CRTDBG_MAP_ALLOC)
else()
  option(ASAN "Build with AddressSanitizer (finds leaks)" OFF)
  if(ASAN)
    target_compile_options(app PRIVATE -fsanitize=address -g)
    target_link_options(app PRIVATE -fsanitize=address)
  endif()
endif()