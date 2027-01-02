#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace aurel::container {
enum class TrackKind { video, audio, subtitles, other };
struct Mp4SampleToChunk { std::uint32_t first_chunk{}, samples_per_chunk{}, sample_description_index{}; };
struct Mp4TimeRun { std::uint32_t sample_count{}, sample_delta{}; };
struct Mp4CompositionRun { std::uint32_t sample_count{}; std::int64_t offset{}; };
struct SampleLocation {
 std::uint32_t sample_index{};
 std::uint64_t offset{};
 std::uint32_t size{};
 std::int64_t dts{};
 std::int64_t pts{};
 std::uint32_t duration{};
 bool is_sync{};
};
struct Mp4SampleTable {
 std::uint32_t default_sample_size{};
 std::uint32_t sample_count{};
 std::vector<std::uint32_t> sample_sizes;
 std::vector<std::uint64_t> chunk_offsets;
 std::vector<Mp4SampleToChunk> sample_to_chunk;
 std::vector<Mp4TimeRun> decode_time_runs;
 std::vector<Mp4CompositionRun> composition_time_runs;
 std::vector<std::uint32_t> sync_samples;
 bool has_sync_table{};
 std::vector<std::uint64_t> sample_prefix_offsets;
 [[nodiscard]] std::optional<SampleLocation> locate(std::uint32_t sample_index) const;
};
struct TrackInfo {
 std::uint64_t number{};
 TrackKind kind{TrackKind::other};
 std::string codec;
 std::string codec_profile;
 // Raw codec initialization data from Matroska CodecPrivate or MP4 sample-entry boxes.
 std::vector<std::uint8_t> codec_private_data;
 std::string language{"und"};
 std::string name;
 std::uint64_t duration_ms{};
 std::uint32_t time_scale{};
 std::uint32_t width{};
 std::uint32_t height{};
 std::uint32_t channels{};
 std::uint32_t bits_per_sample{};
 double sample_rate{};
 std::uint64_t default_duration_ns{};
 bool is_default{};
 std::optional<Mp4SampleTable> mp4_samples;
};
struct MediaInfo {
 std::string container;
 std::uint64_t file_size{};
 std::uint64_t duration_ms{};
 // Matroska timestamp scale in nanoseconds per tick (default: 1 ms).
 std::uint64_t matroska_timecode_scale_ns{1000000};
 std::vector<TrackInfo> tracks;
};
}
