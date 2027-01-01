#pragma once
#include "aurel/container/matroska_block.hpp"
#include <cstdint>
#include <optional>
#include <vector>

namespace aurel::container {
struct MatroskaPacket {
 MatroskaBlock block;
 std::int64_t timestamp{};
 std::optional<std::uint64_t> duration;
 bool keyframe{};
 bool from_simple_block{};
};
struct MatroskaClusterInfo {
 std::uint64_t timecode{};
 std::vector<MatroskaPacket> packets;
};
[[nodiscard]] std::optional<MatroskaClusterInfo> parse_matroska_cluster(
 const aurel::io::FileReader& file,std::uint64_t payload_offset,std::uint64_t payload_size);
}
