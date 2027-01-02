#include "aurel/codec/aac_section_data.hpp"
#include <cstdint>
#include <vector>

namespace {
class Bits {
public:
    void put(std::uint32_t value, unsigned width) {
        for (unsigned i = 0; i < width; ++i) {
            const auto bit = (value >> (width - i - 1U)) & 1U;
            if (count_ % 8U == 0U) bytes_.push_back(0U);
            bytes_.back() = static_cast<std::uint8_t>(bytes_.back() |
                (bit << (7U - static_cast<unsigned>(count_ % 8U))));
            ++count_;
        }
    }
    const std::vector<std::uint8_t>& bytes() const { return bytes_; }
private:
    std::vector<std::uint8_t> bytes_;
    std::size_t count_{};
};
}

int main() {
    using namespace aurel::codec;
    AacIcsInfo long_ics{};
    long_ics.window_sequence = 0U;
    long_ics.window_group_count = 1U;
    long_ics.max_sfb = 4U;
    Bits long_bits;
    long_bits.put(1U, 4U); long_bits.put(2U, 5U); // codebook 1, two bands
    long_bits.put(0U, 4U); long_bits.put(2U, 5U); // zero book, two bands
    AacBitReader reader(long_bits.bytes());
    const auto parsed = parse_aac_lc_section_data(reader, long_ics);
    if (parsed.status != AacSectionDataStatus::success ||
        parsed.data.codebooks[0][0] != 1U ||
        parsed.data.codebooks[0][1] != 1U ||
        parsed.data.codebooks[0][2] != 0U ||
        parsed.data.codebooks[0][3] != 0U) return 1;

    AacIcsInfo short_ics{};
    short_ics.window_sequence = 2U;
    short_ics.window_group_count = 2U;
    short_ics.max_sfb = 2U;
    Bits short_bits;
    short_bits.put(11U, 4U); short_bits.put(2U, 3U);
    short_bits.put(3U, 4U); short_bits.put(2U, 3U);
    AacBitReader short_reader(short_bits.bytes());
    const auto short_result = parse_aac_lc_section_data(short_reader, short_ics);
    if (short_result.status != AacSectionDataStatus::success ||
        short_result.data.codebooks[0][0] != 11U ||
        short_result.data.codebooks[1][0] != 3U) return 2;

    Bits invalid;
    invalid.put(12U, 4U);
    AacBitReader invalid_reader(invalid.bytes());
    if (parse_aac_lc_section_data(invalid_reader, long_ics).status !=
        AacSectionDataStatus::invalid_codebook) return 3;

    // AAC-LC reserves codebook 12; 13 is noise and 14/15 are intensity.
    for (std::uint32_t special_codebook : {13U, 14U, 15U}) {
        AacIcsInfo one_band{};
        one_band.window_sequence = 0U;
        one_band.window_group_count = 1U;
        one_band.max_sfb = 1U;
        Bits special;
        special.put(special_codebook, 4U);
        special.put(1U, 5U);
        AacBitReader special_reader(special.bytes());
        const auto special_result = parse_aac_lc_section_data(special_reader, one_band);
        if (special_result.status != AacSectionDataStatus::success ||
            special_result.data.codebooks[0][0] != special_codebook) return 9;
    }

    Bits truncated;
    truncated.put(1U, 4U);
    AacBitReader truncated_reader(truncated.bytes());
    if (parse_aac_lc_section_data(truncated_reader, long_ics).status !=
        AacSectionDataStatus::truncated) return 4;

    Bits overrun;
    overrun.put(1U, 4U); overrun.put(5U, 5U);
    AacBitReader overrun_reader(overrun.bytes());
    if (parse_aac_lc_section_data(overrun_reader, long_ics).status !=
        AacSectionDataStatus::invalid_section_length) return 5;
    AacIcsInfo escaped_ics{};
    escaped_ics.window_sequence = 0U;
    escaped_ics.window_group_count = 1U;
    escaped_ics.max_sfb = 32U;
    Bits escaped;
    escaped.put(2U, 4U); escaped.put(31U, 5U); escaped.put(1U, 5U);
    AacBitReader escaped_reader(escaped.bytes());
    const auto escaped_result = parse_aac_lc_section_data(escaped_reader, escaped_ics);
    if (escaped_result.status != AacSectionDataStatus::success ||
        escaped_result.data.codebooks[0][31] != 2U) return 6;

    AacIcsInfo invalid_sequence = long_ics;
    invalid_sequence.window_sequence = 4U;
    AacBitReader empty_reader(std::span<const std::uint8_t>{});
    if (parse_aac_lc_section_data(empty_reader, invalid_sequence).status !=
        AacSectionDataStatus::invalid_ics) return 7;

    AacIcsInfo invalid_long_groups = long_ics;
    invalid_long_groups.window_group_count = 2U;
    AacBitReader empty_group_reader(std::span<const std::uint8_t>{});
    if (parse_aac_lc_section_data(empty_group_reader, invalid_long_groups).status !=
        AacSectionDataStatus::invalid_ics) return 8;
    return 0;
}
