#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace aurel::codec {
struct FlacFrameHeader {
    std::uint64_t number{};
    bool variable_blocking{};
    std::uint32_t block_size{};
    std::uint32_t sample_rate{};
    std::uint8_t channel_assignment{};
    std::uint8_t channels{};
    std::uint8_t bits_per_sample{};
    std::size_t header_size{};
};

// Parses and CRC-8-validates one FLAC frame header. STREAMINFO values are
// required when the header uses the "get from STREAMINFO" code.
[[nodiscard]] std::optional<FlacFrameHeader> parse_flac_frame_header(
    std::span<const std::uint8_t> bytes,
    std::uint32_t streaminfo_sample_rate = 0,
    std::uint8_t streaminfo_bits_per_sample = 0);
}
