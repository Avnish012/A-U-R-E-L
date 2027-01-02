#include "aurel/codec/flac_stream_info.hpp"
#include <algorithm>
#include <cstddef>

namespace aurel::codec {
namespace {
std::optional<FlacStreamInfo> parse_block(std::span<const std::uint8_t> b) {
    if (b.size() != 34U) return std::nullopt;
    FlacStreamInfo s;
    s.min_block_size = static_cast<std::uint16_t>((std::uint16_t(b[0]) << 8U) | b[1]);
    s.max_block_size = static_cast<std::uint16_t>((std::uint16_t(b[2]) << 8U) | b[3]);
    s.min_frame_size = (std::uint32_t(b[4]) << 16U) | (std::uint32_t(b[5]) << 8U) | b[6];
    s.max_frame_size = (std::uint32_t(b[7]) << 16U) | (std::uint32_t(b[8]) << 8U) | b[9];
    const std::uint64_t packed = (std::uint64_t(b[10]) << 56U) |
        (std::uint64_t(b[11]) << 48U) | (std::uint64_t(b[12]) << 40U) |
        (std::uint64_t(b[13]) << 32U) | (std::uint64_t(b[14]) << 24U) |
        (std::uint64_t(b[15]) << 16U) | (std::uint64_t(b[16]) << 8U) | b[17];
    s.sample_rate = static_cast<std::uint32_t>((packed >> 44U) & 0xFFFFFU);
    s.channels = static_cast<std::uint8_t>(((packed >> 41U) & 7U) + 1U);
    s.bits_per_sample = static_cast<std::uint8_t>(((packed >> 36U) & 31U) + 1U);
    s.total_samples = packed & 0xFFFFFFFFFULL;
    std::copy_n(b.begin() + 18, 16, s.md5.begin());
    if (s.min_block_size < 16U || s.max_block_size < s.min_block_size ||
        s.sample_rate == 0U || s.sample_rate > 655350U ||
        s.channels == 0U || s.channels > 8U ||
        s.bits_per_sample < 4U || s.bits_per_sample > 32U) return std::nullopt;
    if ((s.min_frame_size != 0U && s.max_frame_size != 0U &&
         s.max_frame_size < s.min_frame_size)) return std::nullopt;
    return s;
}
}
std::optional<FlacStreamInfo> parse_flac_stream_info(std::span<const std::uint8_t> bytes) {
    if (bytes.size() == 34U) return parse_block(bytes);
    std::size_t p = 0;
    if (bytes.size() >= 4U && bytes[0] == 'f' && bytes[1] == 'L' &&
        bytes[2] == 'a' && bytes[3] == 'C') p = 4U;
    else if (bytes.size() >= 4U) p = 4U; // ISO-BMFF dfLa FullBox version/flags.
    if (bytes.size() - p < 4U) return std::nullopt;
    while (bytes.size() - p >= 4U) {
        const std::uint8_t type = bytes[p] & 0x7FU;
        const bool last = (bytes[p] & 0x80U) != 0U;
        const std::size_t length = (std::size_t(bytes[p + 1U]) << 16U) |
            (std::size_t(bytes[p + 2U]) << 8U) | bytes[p + 3U];
        p += 4U;
        if (length > bytes.size() - p) return std::nullopt;
        if (type == 0U) return parse_block(bytes.subspan(p, length));
        p += length;
        if (last) break;
    }
    return std::nullopt;
}
}
