#include "aurel/codec/pcm_s16le_decoder.hpp"
#include <cstddef>

namespace aurel::codec {
std::optional<std::vector<float>> decode_pcm_s16le(
    std::span<const std::uint8_t> bytes, std::uint32_t channels) {
    if (channels == 0) return std::nullopt;
    const std::size_t frame_bytes = static_cast<std::size_t>(channels) * 2U;
    if (bytes.size() % frame_bytes != 0) return std::nullopt;

    std::vector<float> samples;
    samples.reserve(bytes.size() / 2U);
    for (std::size_t i = 0; i < bytes.size(); i += 2U) {
        const std::uint32_t raw =
            static_cast<std::uint32_t>(bytes[i]) |
            (static_cast<std::uint32_t>(bytes[i + 1U]) << 8U);
        const std::int32_t signed_value =
            raw >= 0x8000U ? static_cast<std::int32_t>(raw) - 65536
                           : static_cast<std::int32_t>(raw);
        samples.push_back(static_cast<float>(signed_value) / 32768.0F);
    }
    return samples;
}
}
