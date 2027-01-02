#pragma once
#include <array>
#include <cstdint>
#include "aurel/codec/aac_bit_reader.hpp"
#include "aurel/codec/aac_section_data.hpp"

namespace aurel::codec {
enum class AacScalefactorDataStatus {
    success,
    truncated,
    invalid_section_data,
    invalid_codebook,
    scalefactor_out_of_range
};

struct AacScalefactorData {
    std::uint8_t window_group_count{};
    std::uint8_t max_sfb{};
    std::array<std::array<std::uint8_t, 64>, 8> scalefactors{};
    std::array<std::array<std::int16_t, 64>, 8> noise_energies{};
    std::array<std::array<std::int16_t, 64>, 8> intensity_positions{};
    bool has_noise{};
    bool has_intensity{};
};

struct AacScalefactorDataResult {
    AacScalefactorDataStatus status{AacScalefactorDataStatus::truncated};
    AacScalefactorData data{};
};

// Decodes the non-error-resilient AAC-LC scale_factor_data() payload.
// The first PNS band uses its 9-bit PCM seed; all later PNS bands and
// intensity bands use the scalefactor Huffman codebook.
[[nodiscard]] AacScalefactorDataResult
parse_aac_lc_scalefactor_data(
    AacBitReader& bits,
    const AacSectionData& sections,
    std::uint8_t global_gain) noexcept;
}
