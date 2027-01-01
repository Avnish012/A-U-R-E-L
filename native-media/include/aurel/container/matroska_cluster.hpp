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
 std::int64_t timestamp_ns{};
 std::optional<std::uint64_t> duration_ns;
};
struct MatroskaClusterInfo {
 std::uint64_t timecode{};
 std::vector<MatroskaPacket> packets;
 std::uint64_t timecode_scale_ns{1000000};
};
[[nodiscard]] bool normalize_matroska_cluster_timestamps(MatroskaClusterInfo& cluster,std::uint64_t timecode_scale_ns);
[[nodiscard]] std::optional<MatroskaClusterInfo> parse_matroska_cluster(
 const aurel::io::FileReader& file,std::uint64_t payload_offset,std::uint64_t payload_size);
}
