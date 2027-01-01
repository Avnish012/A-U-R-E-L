#pragma once
#include "aurel/container/media_info.hpp"
#include "aurel/container/matroska_block.hpp"
#include <cstdint>
#include <vector>
namespace aurel::container {
struct MediaPacket {
 std::uint64_t track_id{};
 TrackKind kind{TrackKind::other};
 std::string codec;
 std::int64_t timestamp_ns{};
 std::uint64_t file_offset{};
 std::uint64_t size{};
 std::uint64_t duration_ns{};
 bool has_duration{};
 bool keyframe{};
 std::vector<MatroskaFrameRange> frames;
};
}
