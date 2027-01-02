#pragma once

#include <cstdint>
#include <span>

namespace aurel::codec {

// AAC-LC sampling_frequency_index values 0..12 (96 kHz through 7.35 kHz).
// Returns the normative scalefactor-band boundaries for 1024-sample long
// windows or 128-sample short windows. An empty span means unsupported index.
[[nodiscard]] std::span<const std::uint16_t>
aac_lc_scalefactor_band_offsets(std::uint8_t sampling_frequency_index,
                                bool short_window) noexcept;

}
