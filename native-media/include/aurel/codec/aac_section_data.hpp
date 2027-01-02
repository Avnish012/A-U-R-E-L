#pragma once
#include <array>
#include <cstdint>
#include "aurel/codec/aac_bit_reader.hpp"
#include "aurel/codec/aac_ics_info.hpp"

namespace aurel::codec {
enum class AacSectionDataStatus {
    success,
    truncated,
    invalid_ics,
    invalid_codebook,
    invalid_section_length
};

struct AacSectionData {
    std::uint8_t window_group_count{};
    std::uint8_t max_sfb{};
    std::array<std::array<std::uint8_t, 64>, 8> codebooks{};
};

struct AacSectionDataResult {
    AacSectionDataStatus status{AacSectionDataStatus::truncated};
    AacSectionData data{};
};

// Parses AAC-LC section_data for one channel. The caller supplies the ICS
// grouping; scalefactors, tools and spectral coefficients follow this syntax.
[[nodiscard]] AacSectionDataResult
parse_aac_lc_section_data(AacBitReader& bits, const AacIcsInfo& ics) noexcept;
}
