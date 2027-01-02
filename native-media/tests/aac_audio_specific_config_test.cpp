#include "aurel/codec/aac_audio_specific_config.hpp"
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    using aurel::codec::parse_aac_audio_specific_config;
    // AAC-LC, 44.1 kHz, stereo, 1024-sample frame configuration.
    const std::vector<std::uint8_t> lc_44100_stereo{0x12, 0x10};
    const auto lc = parse_aac_audio_specific_config(lc_44100_stereo);
    if (!lc || lc->audio_object_type != 2U ||
        lc->sampling_frequency != 44100U ||
        lc->channel_configuration != 2U ||
        lc->channel_count != 2U ||
        lc->frame_length_flag || lc->depends_on_core_coder ||
        lc->extension_flag) {
        std::cerr << "AAC-LC 44.1 kHz stereo config failed\n";
        return 1;
    }

    // AAC-LC, 48 kHz, mono.
    const std::vector<std::uint8_t> lc_48000_mono{0x11, 0x88};
    const auto mono = parse_aac_audio_specific_config(lc_48000_mono);
    if (!mono || mono->audio_object_type != 2U ||
        mono->sampling_frequency != 48000U || mono->channel_count != 1U) {
        std::cerr << "AAC-LC 48 kHz mono config failed\n";
        return 1;
    }

    const std::vector<std::uint8_t> empty{};
    const std::vector<std::uint8_t> truncated{0x12};
    const std::vector<std::uint8_t> reserved_frequency{0x17, 0x90};
    const std::vector<std::uint8_t> pce_channels{0x12, 0x00};
    if (parse_aac_audio_specific_config(empty) ||
        parse_aac_audio_specific_config(truncated) ||
        parse_aac_audio_specific_config(reserved_frequency) ||
        parse_aac_audio_specific_config(pce_channels)) {
        std::cerr << "Invalid AAC config was accepted\n";
        return 1;
    }
    std::cout << "AAC AudioSpecificConfig tests passed\n";
    return 0;
}
