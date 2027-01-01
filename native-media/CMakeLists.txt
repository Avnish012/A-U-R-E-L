cmake_minimum_required(VERSION 3.20)
project(AurelNativeMedia VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(aurel-media-inspect src/main.cpp)
if(MSVC)
  target_compile_options(aurel-media-inspect PRIVATE /W4 /permissive-)
else()
  target_compile_options(aurel-media-inspect PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()
