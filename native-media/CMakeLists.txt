cmake_minimum_required(VERSION 3.20)
project(AurelNativeMedia VERSION 0.38.0 LANGUAGES CXX)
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
  src/pcm_s16le_decoder.cpp
  src/pcm_integer_decoder.cpp
  src/pcm_float_decoder.cpp
  src/aac_audio_specific_config.cpp
  src/aac_bit_reader.cpp
  src/aac_raw_data_block.cpp
  src/aac_ics_info.cpp
  src/aac_channel_element.cpp
  src/aac_section_data.cpp
  src/aac_scalefactor_huffman.cpp
  src/aac_scalefactor_data.cpp
  src/aac_spectral_huffman.cpp
  src/aac_spectral_data.cpp
  src/aac_scalefactor_band_offsets.cpp
  src/flac_stream_info.cpp
  src/flac_frame_header.cpp
  src/flac_residual_decoder.cpp
  src/flac_subframe_decoder.cpp
  src/flac_frame_decoder.cpp
  src/pcm_audio_pipeline.cpp
  src/pcm_audio_playback_session.cpp
  src/audio_sample_clock.cpp
)
if(WIN32)
  target_sources(aurel_media PRIVATE src/wasapi_audio_output.cpp)
  target_link_libraries(aurel_media PRIVATE ole32 uuid)
else()
  target_sources(aurel_media PRIVATE src/audio_output_unsupported.cpp)
endif()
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
 add_executable(aurel-media-packet-queue-tests tests/media_packet_queue_test.cpp)
 target_link_libraries(aurel-media-packet-queue-tests PRIVATE aurel_media)
 add_test(NAME aurel-media-packet-queue-tests COMMAND aurel-media-packet-queue-tests)
 add_executable(aurel-pcm-integer-tests tests/pcm_integer_decoder_test.cpp)
 target_link_libraries(aurel-pcm-integer-tests PRIVATE aurel_media)
 add_test(NAME aurel-pcm-integer-tests COMMAND aurel-pcm-integer-tests)
 add_executable(aurel-pcm-float-tests tests/pcm_float_decoder_test.cpp)
 target_link_libraries(aurel-pcm-float-tests PRIVATE aurel_media)
 add_test(NAME aurel-pcm-float-tests COMMAND aurel-pcm-float-tests)
 add_executable(aurel-aac-bit-reader-tests tests/aac_bit_reader_test.cpp)
 target_link_libraries(aurel-aac-bit-reader-tests PRIVATE aurel_media)
 add_test(NAME aurel-aac-bit-reader-tests COMMAND aurel-aac-bit-reader-tests)
 add_executable(aurel-aac-channel-element-tests tests/aac_channel_element_test.cpp)
 target_link_libraries(aurel-aac-channel-element-tests PRIVATE aurel_media)
 add_test(NAME aurel-aac-channel-element-tests COMMAND aurel-aac-channel-element-tests)
 add_executable(aurel-aac-ics-info-tests tests/aac_ics_info_test.cpp)
 target_link_libraries(aurel-aac-ics-info-tests PRIVATE aurel_media)
 add_test(NAME aurel-aac-ics-info-tests COMMAND aurel-aac-ics-info-tests)
 add_executable(aurel-aac-spectral-huffman-tests tests/aac_spectral_huffman_test.cpp)
 target_link_libraries(aurel-aac-spectral-huffman-tests PRIVATE aurel_media)
 add_test(NAME aurel-aac-spectral-huffman-tests COMMAND aurel-aac-spectral-huffman-tests)
 add_executable(aurel-aac-spectral-data-tests tests/aac_spectral_data_test.cpp)
 target_link_libraries(aurel-aac-spectral-data-tests PRIVATE aurel_media)
 add_test(NAME aurel-aac-spectral-data-tests COMMAND aurel-aac-spectral-data-tests)
 add_executable(aurel-aac-scalefactor-huffman-tests tests/aac_scalefactor_huffman_test.cpp)
 target_link_libraries(aurel-aac-scalefactor-huffman-tests PRIVATE aurel_media)
 add_test(NAME aurel-aac-scalefactor-huffman-tests COMMAND aurel-aac-scalefactor-huffman-tests)
 add_executable(aurel-aac-section-data-tests tests/aac_section_data_test.cpp)
 target_link_libraries(aurel-aac-section-data-tests PRIVATE aurel_media)
 add_test(NAME aurel-aac-section-data-tests COMMAND aurel-aac-section-data-tests)
 add_executable(aurel-aac-raw-data-block-tests tests/aac_raw_data_block_test.cpp)
 target_link_libraries(aurel-aac-raw-data-block-tests PRIVATE aurel_media)
 add_test(NAME aurel-aac-raw-data-block-tests COMMAND aurel-aac-raw-data-block-tests)
 add_executable(aurel-aac-config-tests tests/aac_audio_specific_config_test.cpp)
 target_link_libraries(aurel-aac-config-tests PRIVATE aurel_media)
 add_test(NAME aurel-aac-config-tests COMMAND aurel-aac-config-tests)
 add_executable(aurel-pcm-s16le-tests tests/pcm_s16le_decoder_test.cpp)
 target_link_libraries(aurel-pcm-s16le-tests PRIVATE aurel_media)
 add_test(NAME aurel-pcm-s16le-tests COMMAND aurel-pcm-s16le-tests)
 add_executable(aurel-flac-streaminfo-tests tests/flac_stream_info_test.cpp)
 target_link_libraries(aurel-flac-streaminfo-tests PRIVATE aurel_media)
 add_test(NAME aurel-flac-streaminfo-tests COMMAND aurel-flac-streaminfo-tests)
 add_executable(aurel-flac-frame-header-tests tests/flac_frame_header_test.cpp)
 target_link_libraries(aurel-flac-frame-header-tests PRIVATE aurel_media)
 add_test(NAME aurel-flac-frame-header-tests COMMAND aurel-flac-frame-header-tests)
 add_executable(aurel-flac-residual-decoder-tests tests/flac_residual_decoder_test.cpp)
 target_link_libraries(aurel-flac-residual-decoder-tests PRIVATE aurel_media)
 add_test(NAME aurel-flac-residual-decoder-tests COMMAND aurel-flac-residual-decoder-tests)
 add_executable(aurel-flac-subframe-decoder-tests tests/flac_subframe_decoder_test.cpp)
 target_link_libraries(aurel-flac-subframe-decoder-tests PRIVATE aurel_media)
 add_test(NAME aurel-flac-subframe-decoder-tests COMMAND aurel-flac-subframe-decoder-tests)
 add_executable(aurel-flac-frame-decoder-tests tests/flac_frame_decoder_test.cpp)
 target_link_libraries(aurel-flac-frame-decoder-tests PRIVATE aurel_media)
 add_test(NAME aurel-flac-frame-decoder-tests COMMAND aurel-flac-frame-decoder-tests)
 add_executable(aurel-audio-output-contract-tests tests/audio_output_contract_test.cpp)
 target_link_libraries(aurel-audio-output-contract-tests PRIVATE aurel_media)
 add_test(NAME aurel-audio-output-contract-tests COMMAND aurel-audio-output-contract-tests)
 add_executable(aurel-pcm-audio-pipeline-tests tests/pcm_audio_pipeline_test.cpp)
 target_link_libraries(aurel-pcm-audio-pipeline-tests PRIVATE aurel_media)
 add_test(NAME aurel-pcm-audio-pipeline-tests COMMAND aurel-pcm-audio-pipeline-tests)
 add_executable(aurel-audio-sample-clock-tests tests/audio_sample_clock_test.cpp)
 target_link_libraries(aurel-audio-sample-clock-tests PRIVATE aurel_media)
 add_test(NAME aurel-audio-sample-clock-tests COMMAND aurel-audio-sample-clock-tests)
endif()
