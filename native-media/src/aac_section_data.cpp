#include "aurel/codec/aac_section_data.hpp"
#include <cstdint>

namespace aurel::codec {
AacSectionDataResult
parse_aac_lc_section_data(AacBitReader& bits, const AacIcsInfo& ics) noexcept {
    AacSectionDataResult result{};
    const bool short_window = ics.window_sequence == 2U;
    const unsigned max_allowed_sfb = short_window ? 15U : 51U;
    if (ics.window_sequence > 3U || ics.window_group_count == 0U ||
        ics.window_group_count > 8U || ics.max_sfb > max_allowed_sfb ||
        (!short_window && ics.window_group_count != 1U)) {
        result.status = AacSectionDataStatus::invalid_ics;
        return result;
    }
    result.data.window_group_count = ics.window_group_count;
    result.data.max_sfb = ics.max_sfb;
    const unsigned length_bits = short_window ? 3U : 5U;
    const std::uint32_t escape_value = (1U << length_bits) - 1U;

    for (unsigned group = 0; group < ics.window_group_count; ++group) {
        unsigned sfb = 0;
        while (sfb < ics.max_sfb) {
            std::uint32_t codebook{}, increment{};
            if (!bits.read_bits(4U, codebook)) {
                result.status = AacSectionDataStatus::truncated;
                return result;
            }
            if (codebook == 12U || codebook > 15U) {
                result.status = AacSectionDataStatus::invalid_codebook;
                return result;
            }
            std::uint32_t section_length = 0U;
            do {
                if (!bits.read_bits(length_bits, increment)) {
                    result.status = AacSectionDataStatus::truncated;
                    return result;
                }
                if (increment > 64U - section_length) {
                    result.status = AacSectionDataStatus::invalid_section_length;
                    return result;
                }
                section_length += increment;
            } while (increment == escape_value);

            if (section_length == 0U ||
                section_length > static_cast<std::uint32_t>(ics.max_sfb - sfb)) {
                result.status = AacSectionDataStatus::invalid_section_length;
                return result;
            }
            for (unsigned band = sfb; band < sfb + section_length; ++band)
                result.data.codebooks[group][band] = static_cast<std::uint8_t>(codebook);
            sfb += section_length;
        }
    }
    result.status = AacSectionDataStatus::success;
    return result;
}
}
