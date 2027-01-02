#pragma once
#include <array>
#include <cstdint>
#include "aurel/codec/aac_bit_reader.hpp"

namespace aurel::codec {
enum class AacIcsInfoStatus {
    success,
    truncated,
    invalid_reserved_bit,
    unsupported_prediction
};

struct AacIcsInfo {
    std::uint8_t window_sequence{};
    std::uint8_t window_shape{};
    std::uint8_t max_sfb{};
    std::uint8_t window_group_count{1U};
    std::array<std::uint8_t, 8> window_group_lengths{1U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};
    bool predictor_data_present{};
};

struct AacIcsInfoResult {
    AacIcsInfoStatus status{AacIcsInfoStatus::truncated};
    AacIcsInfo info{};
};

// Parses the ICS header used by AAC-LC. Spectral sections and channel data
// follow this header and are deliberately outside this parser's scope.
[[nodiscard]] AacIcsInfoResult
parse_aac_lc_ics_info(AacBitReader& bits) noexcept;
}
