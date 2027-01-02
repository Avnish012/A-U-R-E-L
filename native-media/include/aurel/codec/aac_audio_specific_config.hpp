#pragma once
#include <cstdint>
#include <optional>
#include <span>

namespace aurel::codec {
struct AacAudioSpecificConfig {
    std::uint32_t audio_object_type{};
    std::uint32_t sampling_frequency{};
    std::uint32_t channel_configuration{};
    std::uint32_t channel_count{};
    bool frame_length_flag{};
    bool depends_on_core_coder{};
    bool extension_flag{};
};

// Parses the AudioSpecificConfig bitstream used by AAC in Matroska and MP4.
// This validates configuration metadata; it does not decode AAC audio.
[[nodiscard]] std::optional<AacAudioSpecificConfig>
parse_aac_audio_specific_config(std::span<const std::uint8_t> bytes);
}
