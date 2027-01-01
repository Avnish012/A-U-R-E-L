#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace aurel::container {
enum class TrackKind { video, audio, subtitles, other };
struct TrackInfo {
 std::uint64_t number{};
 TrackKind kind{TrackKind::other};
 std::string codec;
 std::string language{"und"};
 std::string name;
 std::uint64_t duration_ms{};
 std::uint32_t width{};
 std::uint32_t height{};
 std::uint32_t channels{};
 double sample_rate{};
 bool is_default{};
};
struct MediaInfo {
 std::string container;
 std::uint64_t file_size{};
 std::uint64_t duration_ms{};
 std::vector<TrackInfo> tracks;
};
}
