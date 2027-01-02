#include "aurel/codec/flac_frame_decoder.hpp"
#include "aurel/codec/flac_subframe_decoder.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>

namespace aurel::codec {
namespace {
std::uint16_t crc16(std::span<const std::uint8_t> bytes) {
    std::uint16_t crc = 0;
    for (const auto byte : bytes) {
        crc ^= static_cast<std::uint16_t>(std::uint16_t(byte) << 8U);
        for (unsigned bit = 0; bit < 8U; ++bit)
            crc = (crc & 0x8000U) != 0U
                ? static_cast<std::uint16_t>((crc << 1U) ^ 0x8005U)
                : static_cast<std::uint16_t>(crc << 1U);
    }
    return crc;
}
bool add(std::int64_t a, std::int64_t b, std::int64_t& out) {
    if ((b > 0 && a > std::numeric_limits<std::int64_t>::max() - b) ||
        (b < 0 && a < std::numeric_limits<std::int64_t>::min() - b)) return false;
    out = a + b; return true;
}
bool subtract(std::int64_t a, std::int64_t b, std::int64_t& out) {
    if (b == std::numeric_limits<std::int64_t>::min()) {
        if (a >= 0) return false;
        out = a - b; return true;
    }
    return add(a, -b, out);
}
std::int64_t floor_half(std::int64_t value) {
    return value >= 0 ? value / 2 : -(((-value) + 1) / 2);
}
}
std::optional<FlacFrame> decode_flac_frame(
    std::span<const std::uint8_t> bytes, std::uint32_t stream_rate,
    std::uint8_t stream_channels, std::uint8_t stream_depth) {
    const auto parsed = parse_flac_frame_header(bytes, stream_rate, stream_depth);
    if (!parsed || parsed->channels != stream_channels ||
        parsed->sample_rate != stream_rate || parsed->bits_per_sample != stream_depth ||
        parsed->header_size > bytes.size()) return std::nullopt;
    const auto& h = *parsed;
    std::size_t bit_offset = h.header_size * 8U;
    std::vector<std::vector<std::int64_t>> channels;
    channels.reserve(h.channels);
    for (std::uint8_t channel = 0; channel < h.channels; ++channel) {
        unsigned depth = h.bits_per_sample;
        if ((h.channel_assignment == 8U && channel == 1U) ||
            (h.channel_assignment == 9U && channel == 0U) ||
            (h.channel_assignment == 10U && channel == 1U)) ++depth;
        if (depth > 32U) return std::nullopt;
        const auto sub = decode_flac_subframe(bytes, bit_offset, h.block_size,
                                               static_cast<std::uint8_t>(depth));
        if (!sub || sub->bits_consumed > std::numeric_limits<std::size_t>::max() - bit_offset)
            return std::nullopt;
        bit_offset += sub->bits_consumed;
        channels.push_back(sub->samples);
    }
    if (bit_offset > std::numeric_limits<std::size_t>::max() - 7U) return std::nullopt;
    const std::size_t aligned = (bit_offset + 7U) & ~std::size_t{7U};
    const std::size_t crc_pos = aligned / 8U;
    if (crc_pos > bytes.size() || bytes.size() - crc_pos < 2U) return std::nullopt;
    const std::uint16_t stored = static_cast<std::uint16_t>(
        (std::uint16_t(bytes[crc_pos]) << 8U) | bytes[crc_pos + 1U]);
    if (crc16(bytes.first(crc_pos)) != stored) return std::nullopt;

    if (h.channel_assignment == 8U) {
        for (std::size_t i = 0; i < h.block_size; ++i)
            if (!subtract(channels[0][i], channels[1][i], channels[1][i])) return std::nullopt;
    } else if (h.channel_assignment == 9U) {
        for (std::size_t i = 0; i < h.block_size; ++i)
            if (!add(channels[0][i], channels[1][i], channels[0][i])) return std::nullopt;
    } else if (h.channel_assignment == 10U) {
        for (std::size_t i = 0; i < h.block_size; ++i) {
            const auto mid = channels[0][i];
            const auto side = channels[1][i];
            std::int64_t doubled_mid = 0, sum = 0, difference = 0;
            if (!add(mid, mid, doubled_mid) ||
                !add(doubled_mid, side & 1, doubled_mid) ||
                !add(doubled_mid, side, sum) ||
                !subtract(doubled_mid, side, difference)) return std::nullopt;
            channels[0][i] = floor_half(sum);
            channels[1][i] = floor_half(difference);
        }
    }
    if (h.block_size > std::numeric_limits<std::size_t>::max() / h.channels)
        return std::nullopt;
    FlacFrame result;
    result.header = h;
    result.bytes_consumed = crc_pos + 2U;
    result.interleaved_samples.reserve(static_cast<std::size_t>(h.block_size) * h.channels);
    for (std::size_t sample = 0; sample < h.block_size; ++sample)
        for (std::size_t channel = 0; channel < h.channels; ++channel)
            result.interleaved_samples.push_back(channels[channel][sample]);
    return result;
}
}
