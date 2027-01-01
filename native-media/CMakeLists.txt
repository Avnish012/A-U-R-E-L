cmake_minimum_required(VERSION 3.20)
project(AurelNativeMedia VERSION 0.10.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
find_package(Threads REQUIRED)
add_library(aurel_media
  src/file_reader.cpp
  src/container_inspector.cpp
  src/mp4_sample_table.cpp
  src/matroska_block.cpp
  src/matroska_cluster.cpp
  src/matroska_segment.cpp
  src/matroska_demuxer.cpp
  src/mp4_demuxer.cpp
)
target_include_directories(aurel_media PUBLIC include)
target_link_libraries(aurel_media PUBLIC Threads::Threads)
add_executable(aurel-media-inspect src/main.cpp)
target_link_libraries(aurel-media-inspect PRIVATE aurel_media)
if(MSVC)
 target_compile_options(aurel_media PRIVATE /W4 /permissive-)
 target_compile_options(aurel-media-inspect PRIVATE /W4 /permissive-)
else()
 target_compile_options(aurel_media PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
 target_compile_options(aurel-media-inspect PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()
include(CTest)
if(BUILD_TESTING)
 add_executable(aurel-file-reader-tests tests/file_reader_test.cpp)
 target_link_libraries(aurel-file-reader-tests PRIVATE aurel_media)
 add_test(NAME aurel-file-reader-tests COMMAND aurel-file-reader-tests)
 add_executable(aurel-container-tests tests/container_inspector_test.cpp)
 target_link_libraries(aurel-container-tests PRIVATE aurel_media)
 add_test(NAME aurel-container-tests COMMAND aurel-container-tests)
 add_executable(aurel-matroska-block-tests tests/matroska_block_test.cpp)
 target_link_libraries(aurel-matroska-block-tests PRIVATE aurel_media)
 add_test(NAME aurel-matroska-block-tests COMMAND aurel-matroska-block-tests)
 add_executable(aurel-matroska-cluster-tests tests/matroska_cluster_test.cpp)
 target_link_libraries(aurel-matroska-cluster-tests PRIVATE aurel_media)
 add_test(NAME aurel-matroska-cluster-tests COMMAND aurel-matroska-cluster-tests)
 add_executable(aurel-matroska-segment-tests tests/matroska_segment_test.cpp)
 target_link_libraries(aurel-matroska-segment-tests PRIVATE aurel_media)
 add_test(NAME aurel-matroska-segment-tests COMMAND aurel-matroska-segment-tests)
 add_executable(aurel-mp4-demuxer-tests tests/mp4_demuxer_test.cpp)
 target_link_libraries(aurel-mp4-demuxer-tests PRIVATE aurel_media)
 add_test(NAME aurel-mp4-demuxer-tests COMMAND aurel-mp4-demuxer-tests)
endif()
