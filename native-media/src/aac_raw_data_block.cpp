#include "aurel/codec/aac_raw_data_block.hpp"
#include <cstdint>
namespace aurel::codec {
namespace {
bool read(AacBitReader& bits, unsigned count, std::uint32_t& value) noexcept {
    return bits.read_bits(count, value);
}
bool skip_bytes(AacBitReader& bits, std::uint32_t count) noexcept {
    if (!bits.byte_aligned()) return false;
    if (count > bits.bits_remaining() / 8U) return false;
    return bits.skip_bits(static_cast<std::size_t>(count) * 8U);
}
}
AacRawDataBlockSummary parse_aac_raw_data_block(std::span<const std::uint8_t> bytes) noexcept {
    AacBitReader bits(bytes);
    AacRawDataBlockSummary result{};
    for (;;) {
        std::uint32_t id{};
        if (!read(bits, 3U, id)) {
            result.status = AacRawDataBlockStatus::missing_end;
            result.bits_consumed = bits.bit_position();
            return result;
        }
        if (id == 7U) { // ID_END
            result.status = AacRawDataBlockStatus::success;
            result.bits_consumed = bits.bit_position();
            return result;
        }
        ++result.element_count;
        if (id == 4U) { // ID_DSE
            std::uint32_t tag{}, align{}, count{};
            if (!read(bits, 4U, tag) || !read(bits, 1U, align) || !read(bits, 8U, count)) {
                result.status = AacRawDataBlockStatus::truncated;
                result.bits_consumed = bits.bit_position();
                return result;
            }
            (void)tag;
            if (count == 255U) {
                std::uint32_t escaped{};
                if (!read(bits, 8U, escaped)) {
                    result.status = AacRawDataBlockStatus::truncated;
                    result.bits_consumed = bits.bit_position();
                    return result;
                }
                count += escaped;
            }
            if (align != 0U && !bits.align_to_byte()) {
                result.status = AacRawDataBlockStatus::truncated;
                result.bits_consumed = bits.bit_position();
                return result;
            }
            if (!skip_bytes(bits, count)) {
                result.status = AacRawDataBlockStatus::truncated;
                result.bits_consumed = bits.bit_position();
                return result;
            }
            ++result.data_stream_elements;
            continue;
        }
        if (id == 6U) { // ID_FIL
            std::uint32_t count{};
            if (!read(bits, 4U, count)) {
                result.status = AacRawDataBlockStatus::truncated;
                result.bits_consumed = bits.bit_position();
                return result;
            }
            if (count == 15U) {
                std::uint32_t escaped{};
                if (!read(bits, 8U, escaped)) {
                    result.status = AacRawDataBlockStatus::truncated;
                    result.bits_consumed = bits.bit_position();
                    return result;
                }
                count += escaped - (escaped != 0U ? 1U : 0U);
            }
            if (!skip_bytes(bits, count)) {
                result.status = AacRawDataBlockStatus::truncated;
                result.bits_consumed = bits.bit_position();
                return result;
            }
            ++result.fill_elements;
            continue;
        }
        result.status = AacRawDataBlockStatus::unsupported_element;
        result.bits_consumed = bits.bit_position();
        return result;
    }
}
}
