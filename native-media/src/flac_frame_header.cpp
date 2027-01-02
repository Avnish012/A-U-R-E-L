#include "aurel/codec/flac_frame_header.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace aurel::codec {
namespace {
std::uint8_t crc8(std::span<const std::uint8_t> bytes) {
    std::uint8_t crc = 0;
    for (const auto byte : bytes) {
        crc = static_cast<std::uint8_t>(crc ^ byte);
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 0x80U) != 0U
                ? static_cast<std::uint8_t>((crc << 1U) ^ 0x07U)
                : static_cast<std::uint8_t>(crc << 1U);
        }
    }
    return crc;
}

bool read_utf8_uint(std::span<const std::uint8_t> bytes, std::size_t& pos,
                    std::uint64_t& value) {
    if (pos >= bytes.size()) return false;
    const std::uint8_t first = bytes[pos++];
    if ((first & 0x80U) == 0U) { value = first; return true; }
    unsigned count = 0;
    std::uint8_t mask = 0x80U;
    while ((first & mask) != 0U) { ++count; mask = static_cast<std::uint8_t>(mask >> 1U); }
    if (count < 2U || count > 7U || bytes.size() - pos < count - 1U) return false;
    value = first & static_cast<std::uint8_t>((1U << (7U - count)) - 1U);
    for (unsigned i = 1; i < count; ++i) {
        const std::uint8_t next = bytes[pos++];
        if ((next & 0xC0U) != 0x80U) return false;
        value = (value << 6U) | (next & 0x3FU);
    }
    const std::array<std::uint64_t, 8> minimum{0,0,0x80ULL,0x800ULL,0x10000ULL,
                                               0x200000ULL,0x4000000ULL,0x80000000ULL};
    return value >= minimum[count] && value <= 0xFFFFFFFFFULL;
}
}

std::optional<FlacFrameHeader> parse_flac_frame_header(
    std::span<const std::uint8_t> bytes, std::uint32_t streaminfo_sample_rate,
    std::uint8_t streaminfo_bits_per_sample) {
    if (bytes.size() < 6U || bytes[0] != 0xFFU ||
        (bytes[1] & 0xFCU) != 0xF8U || (bytes[1] & 0x02U) != 0U ||
        (bytes[3] & 0x01U) != 0U) return std::nullopt;

    const std::uint8_t block_code = bytes[2] >> 4U;
    const std::uint8_t rate_code = bytes[2] & 0x0FU;
    const std::uint8_t assignment = bytes[3] >> 4U;
    const std::uint8_t size_code = (bytes[3] >> 1U) & 7U;
    if (assignment > 10U || size_code == 3U || size_code == 7U || rate_code == 15U)
        return std::nullopt;

    FlacFrameHeader result;
    result.variable_blocking = (bytes[1] & 1U) != 0U;
    result.channel_assignment = assignment;
    result.channels = assignment <= 7U ? static_cast<std::uint8_t>(assignment + 1U) : 2U;

    std::size_t pos = 4U;
    if (!read_utf8_uint(bytes, pos, result.number)) return std::nullopt;

    switch (block_code) {
    case 0U: return std::nullopt;
    case 1U: result.block_size = 192U; break;
    case 2U: case 3U: case 4U: case 5U:
        result.block_size = 576U << (block_code - 2U); break;
    case 6U:
        if (pos >= bytes.size()) return std::nullopt;
        result.block_size = static_cast<std::uint32_t>(bytes[pos++]) + 1U; break;
    case 7U:
        if (bytes.size() - pos < 2U) return std::nullopt;
        result.block_size = (std::uint32_t(bytes[pos]) << 8U) |
                            std::uint32_t(bytes[pos + 1U]);
        pos += 2U; ++result.block_size; break;
    default: result.block_size = 256U << (block_code - 8U); break;
    }

    constexpr std::array<std::uint32_t, 12> rates{
        0U,88200U,176400U,192000U,8000U,16000U,22050U,24000U,32000U,44100U,48000U,96000U};
    if (rate_code == 0U) result.sample_rate = streaminfo_sample_rate;
    else if (rate_code <= 11U) result.sample_rate = rates[rate_code];
    else if (rate_code == 12U) {
        if (pos >= bytes.size()) return std::nullopt;
        result.sample_rate = std::uint32_t(bytes[pos++]) * 1000U;
    } else {
        if (bytes.size() - pos < 2U) return std::nullopt;
        result.sample_rate = (std::uint32_t(bytes[pos]) << 8U) | bytes[pos + 1U];
        pos += 2U;
        if (rate_code == 14U) result.sample_rate *= 10U;
    }

    constexpr std::array<std::uint8_t, 8> depths{0U,8U,12U,0U,16U,20U,24U,0U};
    result.bits_per_sample = size_code == 0U ? streaminfo_bits_per_sample : depths[size_code];
    if (result.sample_rate == 0U || result.bits_per_sample == 0U ||
        result.block_size == 0U || result.block_size > 65535U ||
        pos >= bytes.size()) return std::nullopt;

    if (crc8(bytes.first(pos)) != bytes[pos]) return std::nullopt;
    result.header_size = pos + 1U;
    return result;
}
}
