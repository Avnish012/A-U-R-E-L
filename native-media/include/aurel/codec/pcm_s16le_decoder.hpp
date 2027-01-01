#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace aurel::codec {
// Decodes interleaved signed 16-bit little-endian PCM into normalized float samples.
// Output remains interleaved in the same channel order.
[[nodiscard]] std::optional<std::vector<float>> decode_pcm_s16le(
    std::span<const std::uint8_t> bytes, std::uint32_t channels);
}
