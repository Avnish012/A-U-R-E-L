#include "aurel/codec/aac_channel_element.hpp"
#include "aurel/codec/aac_bit_reader.hpp"
#include <cstdint>

namespace aurel::codec {
AacChannelPairElementResult
parse_aac_lc_cpe_header(std::span<const std::uint8_t> bytes) noexcept {
    AacChannelPairElementResult result{};
    AacBitReader bits(bytes);
    std::uint32_t tag{}, common{};
    if (!bits.read_bits(4U, tag) || !bits.read_bits(1U, common)) {
        result.status = AacChannelElementStatus::truncated;
        return result;
    }
    result.header.element_instance_tag = static_cast<std::uint8_t>(tag);
    result.header.common_window = common != 0U;
    if (common == 0U) {
        result.status = AacChannelElementStatus::success;
        return result;
    }
    const auto ics = parse_aac_lc_ics_info(bits);
    if (ics.status == AacIcsInfoStatus::truncated) {
        result.status = AacChannelElementStatus::truncated;
        return result;
    }
    if (ics.status == AacIcsInfoStatus::unsupported_prediction) {
        result.status = AacChannelElementStatus::unsupported_ics_feature;
        return result;
    }
    if (ics.status != AacIcsInfoStatus::success) {
        result.status = AacChannelElementStatus::invalid_ics;
        return result;
    }
    result.header.ics_info = ics.info;
    std::uint32_t mask{};
    if (!bits.read_bits(2U, mask)) {
        result.status = AacChannelElementStatus::truncated;
        return result;
    }
    if (mask == 3U) {
        result.status = AacChannelElementStatus::invalid_ics;
        return result;
    }
    result.header.ms_mask_present = static_cast<std::uint8_t>(mask);
    if (mask == 1U) {
        const auto count = static_cast<std::uint16_t>(
            static_cast<unsigned>(ics.info.window_group_count) *
            static_cast<unsigned>(ics.info.max_sfb));
        if (count > result.header.ms_used.size()) {
            result.status = AacChannelElementStatus::invalid_ics;
            return result;
        }
        for (std::uint16_t i = 0; i < count; ++i) {
            std::uint32_t used{};
            if (!bits.read_bits(1U, used)) {
                result.status = AacChannelElementStatus::truncated;
                return result;
            }
            result.header.ms_used[i] = static_cast<std::uint8_t>(used);
        }
        result.header.ms_used_count = count;
    } else if (mask == 2U) {
        result.header.ms_used_count = static_cast<std::uint16_t>(
            static_cast<unsigned>(ics.info.window_group_count) *
            static_cast<unsigned>(ics.info.max_sfb));
    }
    result.status = AacChannelElementStatus::success;
    return result;
}

AacSingleChannelElementResult
parse_aac_lc_sce_header(std::span<const std::uint8_t> bytes) noexcept {
    AacSingleChannelElementResult result{};
    AacBitReader bits(bytes);
    std::uint32_t tag{}, gain{};
    if (!bits.read_bits(4U, tag) || !bits.read_bits(8U, gain)) {
        result.status = AacChannelElementStatus::truncated;
        return result;
    }
    result.header.element_instance_tag = static_cast<std::uint8_t>(tag);
    result.header.global_gain = static_cast<std::uint8_t>(gain);
    const auto ics = parse_aac_lc_ics_info(bits);
    if (ics.status == AacIcsInfoStatus::truncated) {
        result.status = AacChannelElementStatus::truncated;
        return result;
    }
    if (ics.status == AacIcsInfoStatus::unsupported_prediction) {
        result.status = AacChannelElementStatus::unsupported_ics_feature;
        return result;
    }
    if (ics.status != AacIcsInfoStatus::success) {
        result.status = AacChannelElementStatus::invalid_ics;
        return result;
    }
    result.header.ics_info = ics.info;
    result.status = AacChannelElementStatus::success;
    return result;
}
}
