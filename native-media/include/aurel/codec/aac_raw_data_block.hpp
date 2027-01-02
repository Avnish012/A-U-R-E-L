#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include "aurel/codec/aac_bit_reader.hpp"

namespace aurel::codec {
enum class AacRawDataBlockStatus {
    success,
    truncated,
    unsupported_element,
    missing_end
};
struct AacRawDataBlockSummary {
    AacRawDataBlockStatus status{AacRawDataBlockStatus::truncated};
    std::size_t element_count{};
    std::size_t data_stream_elements{};
    std::size_t fill_elements{};
    std::size_t bits_consumed{};
};
// Parses top-level AAC raw_data_block elements. Audio-bearing SCE/CPE/CCE/LFE
// and PCE are deliberately reported as unsupported until their syntax is implemented.
[[nodiscard]] AacRawDataBlockSummary
parse_aac_raw_data_block(std::span<const std::uint8_t> bytes) noexcept;
}
