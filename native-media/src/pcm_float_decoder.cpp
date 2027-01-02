#include "aurel/codec/pcm_float_decoder.hpp"
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace aurel::codec {
std::optional<std::vector<float>> decode_pcm_float(
    std::span<const std::uint8_t> bytes, std::uint32_t channels,
    std::uint32_t bits_per_sample, bool big_endian) {
    if (channels == 0U || channels > 32U ||
        (bits_per_sample != 32U && bits_per_sample != 64U) ||
        !std::numeric_limits<float>::is_iec559 ||
        !std::numeric_limits<double>::is_iec559) return std::nullopt;

    const std::size_t sample_bytes = bits_per_sample / 8U;
    const std::size_t frame_bytes = sample_bytes * channels;
    if (bytes.size() % frame_bytes != 0U) return std::nullopt;

    std::vector<float> samples;
    samples.reserve(bytes.size() / sample_bytes);
    for (std::size_t offset = 0; offset < bytes.size(); offset += sample_bytes) {
        std::uint64_t raw = 0;
        for (std::size_t byte = 0; byte < sample_bytes; ++byte) {
            const auto index = big_endian ? byte : sample_bytes - 1U - byte;
            raw = (raw << 8U) | bytes[offset + index];
        }
        const double value = bits_per_sample == 32U
            ? static_cast<double>(std::bit_cast<float>(static_cast<std::uint32_t>(raw)))
            : std::bit_cast<double>(raw);
        if (!std::isfinite(value) || value < -1.0 || value > 1.0) {
            return std::nullopt;
        }
        samples.push_back(static_cast<float>(value));
    }
    return samples;
}
}
