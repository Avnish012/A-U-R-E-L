#include "aurel/codec/aac_scalefactor_band_offsets.hpp"

#include <cstdint>
#include <iostream>
#include <cstddef>
#include <initializer_list>
#include <span>

int main() {
    using aurel::codec::aac_lc_scalefactor_band_offsets;
    for (std::uint8_t index = 0U; index <= 12U; ++index) {
        for (const bool short_window : {false, true}) {
            const auto offsets = aac_lc_scalefactor_band_offsets(index, short_window);
            const std::uint16_t expected_end = short_window ? 128U : 1024U;
            if (offsets.size() < 2U || offsets.front() != 0U ||
                offsets.back() != expected_end) {
                std::cerr << "AAC SWB table has invalid bounds for index "
                          << static_cast<unsigned>(index) << '\n';
                return 1;
            }
            for (std::size_t i = 1U; i < offsets.size(); ++i) {
                if (offsets[i] <= offsets[i - 1U]) {
                    std::cerr << "AAC SWB offsets are not strictly increasing\n";
                    return 2;
                }
            }
        }
    }

    if (!aac_lc_scalefactor_band_offsets(13U, false).empty() ||
        !aac_lc_scalefactor_band_offsets(15U, true).empty()) {
        std::cerr << "Reserved AAC frequency index was accepted\n";
        return 3;
    }

    const auto long_44100 = aac_lc_scalefactor_band_offsets(4U, false);
    const auto short_44100 = aac_lc_scalefactor_band_offsets(4U, true);
    if (long_44100.size() != 50U || short_44100.size() != 15U ||
        long_44100[11] != 48U || long_44100[49] != 1024U ||
        short_44100[14] != 128U) {
        std::cerr << "AAC 44.1 kHz reference SWB table mismatch\n";
        return 4;
    }

    const auto long_7350 = aac_lc_scalefactor_band_offsets(12U, false);
    if (long_7350.size() != aac_lc_scalefactor_band_offsets(11U, false).size()) {
        std::cerr << "AAC 7.35 kHz table mapping mismatch\n";
        return 5;
    }
    std::cout << "AAC scalefactor-band offset tests passed\n";
    return 0;
}
