#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace aurel::codec {
// Decodes interleaved IEEE-754 PCM float32/float64 into normalized float32.
// The byte order is explicit and channel order is preserved.
[[nodiscard]] std::optional<std::vector<float>> decode_pcm_float(
    std::span<const std::uint8_t> bytes, std::uint32_t channels,
    std::uint32_t bits_per_sample, bool big_endian);
}
