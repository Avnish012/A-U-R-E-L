#include "aurel/codec/aac_ics_info.hpp"
#include <cstdint>

namespace aurel::codec {
AacIcsInfoResult parse_aac_lc_ics_info(AacBitReader& bits) noexcept {
    AacIcsInfoResult result{};
    std::uint32_t reserved{}, sequence{}, shape{}, value{};
    if (!bits.read_bits(1U, reserved) ||
        !bits.read_bits(2U, sequence) ||
        !bits.read_bits(1U, shape)) {
        result.status = AacIcsInfoStatus::truncated;
        return result;
    }
    if (reserved != 0U) {
        result.status = AacIcsInfoStatus::invalid_reserved_bit;
        return result;
    }

    result.info.window_sequence = static_cast<std::uint8_t>(sequence);
    result.info.window_shape = static_cast<std::uint8_t>(shape);
    result.info.window_group_count = 1U;
    result.info.window_group_lengths = {1U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};

    if (sequence == 2U) { // EIGHT_SHORT_SEQUENCE
        if (!bits.read_bits(4U, value)) {
            result.status = AacIcsInfoStatus::truncated;
            return result;
        }
        result.info.max_sfb = static_cast<std::uint8_t>(value);
        for (unsigned window = 1U; window < 8U; ++window) {
            std::uint32_t same_group{};
            if (!bits.read_bits(1U, same_group)) {
                result.status = AacIcsInfoStatus::truncated;
                return result;
            }
            if (same_group != 0U) {
                ++result.info.window_group_lengths[result.info.window_group_count - 1U];
            } else {
                ++result.info.window_group_count;
                result.info.window_group_lengths[result.info.window_group_count - 1U] = 1U;
            }
        }
    } else {
        if (!bits.read_bits(6U, value)) {
            result.status = AacIcsInfoStatus::truncated;
            return result;
        }
        result.info.max_sfb = static_cast<std::uint8_t>(value);
        std::uint32_t predictor{};
        if (!bits.read_bits(1U, predictor)) {
            result.status = AacIcsInfoStatus::truncated;
            return result;
        }
        result.info.predictor_data_present = predictor != 0U;
        if (result.info.predictor_data_present) {
            result.status = AacIcsInfoStatus::unsupported_prediction;
            return result;
        }
    }

    result.status = AacIcsInfoStatus::success;
    return result;
}
}
