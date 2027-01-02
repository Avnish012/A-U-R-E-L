#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include "aurel/codec/aac_bit_reader.hpp"
#include "aurel/codec/aac_ics_info.hpp"
#include "aurel/codec/aac_section_data.hpp"

namespace aurel::codec {
enum class AacSpectralDataStatus {
    success, truncated, invalid_layout, invalid_codebook, unsupported_codebook
};
struct AacSpectralData {
    std::array<std::int16_t, 1024> coefficients{};
    std::size_t coefficient_count{1024U};
};
struct AacSpectralDataResult {
    AacSpectralDataStatus status{AacSpectralDataStatus::invalid_layout};
    AacSpectralData data{};
};
// swb_offsets contains max_sfb+1 offsets for one window: 0..1024 for a
// long window, or 0..128 for a short window. Short-window coefficients are
// stored in AAC window order (each window occupies 128 consecutive slots).
// Codebooks 13–15 are syntax-only here; PNS/intensity processing is separate.
[[nodiscard]] AacSpectralDataResult decode_aac_lc_spectral_data(
    AacBitReader& bits, const AacIcsInfo& ics, const AacSectionData& sections,
    std::span<const std::uint16_t> swb_offsets) noexcept;

// Selects the standard AAC-LC SWB table from sampling_frequency_index and
// the ICS window sequence, then decodes spectral data using those boundaries.
[[nodiscard]] AacSpectralDataResult decode_aac_lc_spectral_data(
    AacBitReader& bits, const AacIcsInfo& ics, const AacSectionData& sections,
    std::uint8_t sampling_frequency_index) noexcept;
}
