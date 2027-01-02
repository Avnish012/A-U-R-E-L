#include "aurel/codec/aac_spectral_data.hpp"
#include "aurel/codec/aac_spectral_huffman.hpp"
#include "aurel/codec/aac_scalefactor_band_offsets.hpp"
#include <cstddef>
#include <cstdint>

namespace aurel::codec {
AacSpectralDataResult decode_aac_lc_spectral_data(
    AacBitReader& bits, const AacIcsInfo& ics, const AacSectionData& sections,
    std::span<const std::uint16_t> swb_offsets) noexcept {
    AacSpectralDataResult result{};
    const bool short_window = ics.window_sequence == 2U;
    if (ics.window_sequence > 3U || ics.window_group_count == 0U ||
        ics.window_group_count > 8U || sections.window_group_count != ics.window_group_count ||
        sections.max_sfb != ics.max_sfb ||
        swb_offsets.size() != static_cast<std::size_t>(ics.max_sfb) + 1U ||
        swb_offsets.empty() || swb_offsets.front() != 0U) {
        result.status = AacSpectralDataStatus::invalid_layout;
        return result;
    }
    const std::uint16_t window_limit = short_window ? 128U : 1024U;
    if (swb_offsets.back() > window_limit) {
        result.status = AacSpectralDataStatus::invalid_layout;
        return result;
    }
    for (std::size_t i = 1U; i < swb_offsets.size(); ++i) {
        if (swb_offsets[i] <= swb_offsets[i - 1U]) {
            result.status = AacSpectralDataStatus::invalid_layout;
            return result;
        }
    }

    unsigned total_windows = 0U;
    for (unsigned group = 0U; group < ics.window_group_count; ++group) {
        const auto length = ics.window_group_lengths[group];
        if (length == 0U || total_windows + length > (short_window ? 8U : 1U)) {
            result.status = AacSpectralDataStatus::invalid_layout;
            return result;
        }
        total_windows += length;
    }
    if (total_windows != (short_window ? 8U : 1U)) {
        result.status = AacSpectralDataStatus::invalid_layout;
        return result;
    }

    AacBitReader candidate = bits;
    unsigned first_window = 0U;
    for (unsigned group = 0U; group < ics.window_group_count; ++group) {
        for (unsigned sfb = 0U; sfb < ics.max_sfb; ++sfb) {
            const auto codebook = sections.codebooks[group][sfb];
            if (codebook > 15U || codebook == 12U) {
                result.status = AacSpectralDataStatus::invalid_codebook;
                return result;
            }
            const auto width = static_cast<unsigned>(swb_offsets[sfb + 1U] - swb_offsets[sfb]);
            if (codebook >= 1U && codebook <= 11U) {
                const unsigned tuple_width = codebook <= 4U ? 4U : 2U;
                if ((width % tuple_width) != 0U) {
                    result.status = AacSpectralDataStatus::invalid_layout;
                    return result;
                }
            }
            for (unsigned window_in_group = 0U;
                 window_in_group < ics.window_group_lengths[group]; ++window_in_group) {
                const unsigned window = first_window + window_in_group;
                const std::size_t band_start =
                    static_cast<std::size_t>(window) * (short_window ? 128U : 1024U) +
                    swb_offsets[sfb];
                if (codebook == 0U || codebook >= 13U) continue;

                const unsigned tuple_width = codebook <= 4U ? 4U : 2U;
                for (unsigned offset = 0U; offset < width; offset += tuple_width) {
                    const auto decoded = decode_aac_spectral_huffman(candidate, codebook);
                    if (decoded.status == AacSpectralHuffmanStatus::truncated) {
                        result.status = AacSpectralDataStatus::truncated;
                        return result;
                    }
                    if (decoded.status == AacSpectralHuffmanStatus::unsupported_codebook) {
                        result.status = AacSpectralDataStatus::unsupported_codebook;
                        return result;
                    }
                    if (decoded.status != AacSpectralHuffmanStatus::success) {
                        result.status = AacSpectralDataStatus::invalid_codebook;
                        return result;
                    }
                    for (unsigned component = 0U; component < tuple_width; ++component) {
                        result.data.coefficients[band_start + offset + component] =
                            decoded.tuple.values[component];
                    }
                }
            }
        }
        first_window += ics.window_group_lengths[group];
    }
    bits = candidate;
    result.status = AacSpectralDataStatus::success;
    return result;
}

AacSpectralDataResult decode_aac_lc_spectral_data(
    AacBitReader& bits, const AacIcsInfo& ics, const AacSectionData& sections,
    std::uint8_t sampling_frequency_index) noexcept {
    const auto offsets = aac_lc_scalefactor_band_offsets(
        sampling_frequency_index, ics.window_sequence == 2U);
    if (offsets.empty() || offsets.size() <= ics.max_sfb) {
        AacSpectralDataResult result{};
        result.status = AacSpectralDataStatus::invalid_layout;
        return result;
    }
    return decode_aac_lc_spectral_data(bits, ics, sections,
        offsets.first(static_cast<std::size_t>(ics.max_sfb) + 1U));
}
}
