#include "aurel/codec/aac_channel_element.hpp"
#include "aurel/codec/aac_bit_reader.hpp"
#include <cstdint>

namespace aurel::codec {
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
