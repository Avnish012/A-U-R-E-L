#pragma once
#include <array>\n#include <cstdint>
#include <span>
#include "aurel/codec/aac_ics_info.hpp"

namespace aurel::codec {
enum class AacChannelElementStatus {
    success,
    truncated,
    invalid_ics,
    unsupported_ics_feature
};

struct AacChannelPairElementHeader {
    std::uint8_t element_instance_tag{};
    bool common_window{};
    AacIcsInfo ics_info{};
    std::uint8_t ms_mask_present{};
    std::uint16_t ms_used_count{};
    std::array<std::uint8_t, 512> ms_used{};
};

struct AacChannelPairElementResult {
    AacChannelElementStatus status{AacChannelElementStatus::truncated};
    AacChannelPairElementHeader header{};
};

[[nodiscard]] AacChannelPairElementResult
parse_aac_lc_cpe_header(std::span<const std::uint8_t> bytes) noexcept;

struct AacSingleChannelElementHeader {
    std::uint8_t element_instance_tag{};
    std::uint8_t global_gain{};
    AacIcsInfo ics_info{};
};

struct AacSingleChannelElementResult {
    AacChannelElementStatus status{AacChannelElementStatus::truncated};
    AacSingleChannelElementHeader header{};
};

// Parses the SCE prefix through global_gain and ics_info. Section,
// scalefactor, tool flags and spectral payload are intentionally not consumed.
[[nodiscard]] AacSingleChannelElementResult
parse_aac_lc_sce_header(std::span<const std::uint8_t> bytes) noexcept;
}
