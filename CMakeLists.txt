cmake_minimum_required(VERSION 3.29)
project(otoha LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# nanoha enables C++ AMP by default.
get_filename_component(_compiler_name "${CMAKE_CXX_COMPILER}" NAME_WE)
if(_compiler_name STREQUAL "nanoha")
  set(NANOHA_NO_AMP -fno-cxx-amp)
endif()

add_subdirectory(src)
