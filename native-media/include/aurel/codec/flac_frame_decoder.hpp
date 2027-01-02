#pragma once
#include "aurel/codec/flac_frame_header.hpp"
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace aurel::codec {
struct FlacFrame {
    FlacFrameHeader header;
    // Interleaved signed PCM samples, one value per channel per sample frame.
    std::vector<std::int64_t> interleaved_samples;
    std::size_t bytes_consumed{};
};

// Decodes one complete FLAC frame, including subframes, stereo decorrelation,
// byte alignment, and the trailing CRC-16. Input may contain subsequent frames.
[[nodiscard]] std::optional<FlacFrame> decode_flac_frame(
    std::span<const std::uint8_t> bytes,
    std::uint32_t streaminfo_sample_rate,
    std::uint8_t streaminfo_channels,
    std::uint8_t streaminfo_bits_per_sample);
}
