#include "aurel/codec/aac_scalefactor_data.hpp"
#include <cstdint>
#include <string_view>
#include <vector>

namespace {
std::vector<std::uint8_t> pack_bits(std::string_view text) {
    std::vector<std::uint8_t> bytes((text.size() + 7U) / 8U, 0U);
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '1') {
            bytes[i / 8U] |= static_cast<std::uint8_t>(1U << (7U - (i % 8U)));
        }
    }
    return bytes;
}
}

int main() {
    using namespace aurel::codec;

    AacSectionData sections{};
    sections.window_group_count = 1U;
    sections.max_sfb = 5U;
    sections.codebooks[0][0] = 1U;
    sections.codebooks[0][1] = 0U;
    sections.codebooks[0][2] = 13U;
    sections.codebooks[0][3] = 13U;
    sections.codebooks[0][4] = 14U;

    // Spectral delta 0, first PNS PCM value 256, PNS delta -1,
    // intensity-position delta +1. The zero book consumes no bits.
    const auto bytes = pack_bits("0" "100000000" "100" "1010");
    AacBitReader bits(bytes);
    const auto decoded = parse_aac_lc_scalefactor_data(bits, sections, 100U);
    if (decoded.status != AacScalefactorDataStatus::success) return 1;
    if (decoded.data.scalefactors[0][0] != 100U) return 2;
    if (decoded.data.scalefactors[0][1] != 0U) return 3;
    if (decoded.data.noise_energies[0][2] != 10) return 4;
    if (decoded.data.noise_energies[0][3] != 9) return 5;
    if (decoded.data.intensity_positions[0][4] != 1) return 6;
    if (!decoded.data.has_noise || !decoded.data.has_intensity) return 7;
    if (bits.bit_position() != 17U) return 8;

    // The first noise value is a 9-bit PCM field, not a Huffman symbol.
    const auto short_noise = pack_bits("10101010");
    AacBitReader short_noise_bits(short_noise);
    AacSectionData noise_only{};
    noise_only.window_group_count = 1U;
    noise_only.max_sfb = 1U;
    noise_only.codebooks[0][0] = 13U;
    if (parse_aac_lc_scalefactor_data(short_noise_bits, noise_only, 100U).status !=
        AacScalefactorDataStatus::truncated) return 9;

    // A spectral scalefactor may not leave the normative 0..255 range.
    const auto positive = pack_bits("1010"); // +1
    AacBitReader positive_bits(positive);
    AacSectionData spectral{};
    spectral.window_group_count = 1U;
    spectral.max_sfb = 1U;
    spectral.codebooks[0][0] = 1U;
    if (parse_aac_lc_scalefactor_data(positive_bits, spectral, 255U).status !=
        AacScalefactorDataStatus::scalefactor_out_of_range) return 10;

    AacSectionData reserved{};
    reserved.window_group_count = 1U;
    reserved.max_sfb = 1U;
    reserved.codebooks[0][0] = 12U;
    const auto empty = pack_bits("");
    AacBitReader reserved_bits(empty);
    if (parse_aac_lc_scalefactor_data(reserved_bits, reserved, 100U).status !=
        AacScalefactorDataStatus::invalid_codebook) return 11;

    return 0;
}
