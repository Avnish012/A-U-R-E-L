#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace aurel::codec {
struct FlacStreamInfo {
    std::uint16_t min_block_size{};
    std::uint16_t max_block_size{};
    std::uint32_t min_frame_size{};
    std::uint32_t max_frame_size{};
    std::uint32_t sample_rate{};
    std::uint8_t channels{};
    std::uint8_t bits_per_sample{};
    std::uint64_t total_samples{};
    std::array<std::uint8_t, 16> md5{};
};

// Parses a raw 34-byte STREAMINFO block, a native fLaC metadata stream,
// or an ISO-BMFF dfLa FullBox payload. Returns nullopt for invalid/truncated data.
[[nodiscard]] std::optional<FlacStreamInfo> parse_flac_stream_info(
    std::span<const std::uint8_t> bytes);
}
