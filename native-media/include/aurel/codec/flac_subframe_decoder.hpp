#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace aurel::codec {
struct FlacSubframeResult {
    std::vector<std::int64_t> samples;
    std::size_t bits_consumed{};
};
[[nodiscard]] std::optional<FlacSubframeResult> decode_flac_subframe(
    std::span<const std::uint8_t> frame_bytes, std::size_t bit_offset,
    std::uint32_t block_size, std::uint8_t channel_bits);
}
