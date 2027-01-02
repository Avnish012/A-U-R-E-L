#include "aurel/codec/pcm_integer_decoder.hpp"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace aurel::codec {
std::optional<std::vector<float>> decode_pcm_integer(
    std::span<const std::uint8_t> bytes, std::uint32_t channels,
    std::uint32_t bits_per_sample, bool big_endian) {
    if (channels == 0U || channels > 32U ||
        (bits_per_sample != 8U && bits_per_sample != 16U &&
         bits_per_sample != 24U && bits_per_sample != 32U)) return std::nullopt;
    const std::size_t sample_bytes = bits_per_sample / 8U;
    const std::size_t frame_bytes = sample_bytes * channels;
    if (bytes.size() % frame_bytes != 0U) return std::nullopt;

    std::vector<float> samples;
    samples.reserve(bytes.size() / sample_bytes);
    const std::uint64_t sign_bit = std::uint64_t{1} << (bits_per_sample - 1U);
    const std::uint64_t modulus = std::uint64_t{1} << bits_per_sample;
    const double scale = static_cast<double>(sign_bit);
    for (std::size_t offset = 0; offset < bytes.size(); offset += sample_bytes) {
        std::uint64_t raw = 0;
        for (std::size_t byte = 0; byte < sample_bytes; ++byte) {
            const auto index = big_endian ? byte : sample_bytes - 1U - byte;
            raw = (raw << 8U) | bytes[offset + index];
        }
        const std::int64_t value = (raw & sign_bit) != 0U
            ? static_cast<std::int64_t>(raw) - static_cast<std::int64_t>(modulus)
            : static_cast<std::int64_t>(raw);
        samples.push_back(static_cast<float>(static_cast<double>(value) / scale));
    }
    return samples;
}
}
