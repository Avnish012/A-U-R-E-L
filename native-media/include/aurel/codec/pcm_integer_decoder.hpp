#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace aurel::codec {
// Decodes interleaved signed integer PCM (8/16/24/32-bit) into normalized float32.
// Byte order is explicit; samples remain interleaved in their original channel order.
[[nodiscard]] std::optional<std::vector<float>> decode_pcm_integer(
    std::span<const std::uint8_t> bytes, std::uint32_t channels,
    std::uint32_t bits_per_sample, bool big_endian);
}
