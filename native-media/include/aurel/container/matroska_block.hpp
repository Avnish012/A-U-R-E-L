#pragma once
#include "aurel/io/file_reader.hpp"
#include <cstdint>
#include <optional>
#include <vector>

namespace aurel::container {
enum class MatroskaLacing { none, xiph, fixed, ebml };
struct MatroskaFrameRange {
 std::uint64_t offset{};
 std::uint64_t size{};
};
struct MatroskaBlock {
 std::uint64_t track_number{};
 std::int16_t relative_timecode{};
 std::uint8_t flags{};
 bool keyframe_flag{};
 bool invisible{};
 bool discardable{};
 MatroskaLacing lacing{MatroskaLacing::none};
 std::vector<MatroskaFrameRange> frames;
};
[[nodiscard]] std::optional<MatroskaBlock> parse_matroska_block(
 const aurel::io::FileReader& file,std::uint64_t payload_offset,std::uint64_t payload_size);
}
