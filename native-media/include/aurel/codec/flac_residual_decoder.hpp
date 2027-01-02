#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace aurel::codec {
// Decodes the FLAC residual coding section, including its 2-bit coding method
// and 4-bit partition order. Returns one signed residual per block sample
// after predictor_order warm-up samples.
[[nodiscard]] std::optional<std::vector<std::int64_t>> decode_flac_residuals(
    std::span<const std::uint8_t> bitstream,
    std::uint32_t block_size,
    std::uint8_t predictor_order);
}
