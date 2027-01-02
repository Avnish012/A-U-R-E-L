#include "aurel/codec/aac_audio_specific_config.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace aurel::codec {
namespace {
class BitReader {
public:
    explicit BitReader(std::span<const std::uint8_t> bytes) : bytes_(bytes) {}
    bool read(unsigned count, std::uint32_t& value) {
        if (count > 32U || count > remaining()) return false;
        value = 0;
        for (unsigned i = 0; i < count; ++i) {
            const auto bit = bit_position_++;
            value = (value << 1U) |
                ((bytes_[bit / 8U] >> (7U - static_cast<unsigned>(bit % 8U))) & 1U);
        }
        return true;
    }
    [[nodiscard]] std::size_t remaining() const {
        const auto total = bytes_.size() * 8U;
        return bit_position_ <= total ? total - bit_position_ : 0U;
    }
private:
    std::span<const std::uint8_t> bytes_;
    std::size_t bit_position_{};
};

bool read_object_type(BitReader& bits, std::uint32_t& value) {
    if (!bits.read(5U, value)) return false;
    if (value == 31U) {
        std::uint32_t escape{};
        if (!bits.read(6U, escape)) return false;
        value = 32U + escape;
    }
    return value != 0U;
}

bool read_frequency(BitReader& bits, std::uint32_t& frequency) {
    static constexpr std::array<std::uint32_t, 13> rates{
        96000U, 88200U, 64000U, 48000U, 44100U, 32000U, 24000U,
        22050U, 16000U, 12000U, 11025U, 8000U, 7350U
    };
    std::uint32_t index{};
    if (!bits.read(4U, index)) return false;
    if (index == 15U) {
        if (!bits.read(24U, frequency)) return false;
        return frequency >= 7350U && frequency <= 768000U;
    }
    if (index >= rates.size()) return false;
    frequency = rates[index];
    return true;
}

std::uint32_t channels_for_configuration(std::uint32_t config) {
    static constexpr std::array<std::uint32_t, 8> channels{
        0U, 1U, 2U, 3U, 4U, 5U, 6U, 8U
    };
    return config < channels.size() ? channels[config] : 0U;
}
}

std::optional<AacAudioSpecificConfig>
parse_aac_audio_specific_config(std::span<const std::uint8_t> bytes) {
    if (bytes.empty() || bytes.size() > 64U) return std::nullopt;
    BitReader bits(bytes);
    AacAudioSpecificConfig config;
    if (!read_object_type(bits, config.audio_object_type) ||
        !read_frequency(bits, config.sampling_frequency) ||
        !bits.read(4U, config.channel_configuration)) return std::nullopt;

    // Channel configuration 0 requires a Program Config Element (PCE), which
    // is intentionally not guessed or partially interpreted here.
    config.channel_count = channels_for_configuration(config.channel_configuration);
    if (config.channel_count == 0U) return std::nullopt;

    // This first parser milestone handles General Audio object types.
    if (config.audio_object_type < 1U || config.audio_object_type > 4U)
        return std::nullopt;

    std::uint32_t flag{};
    if (!bits.read(1U, flag)) return std::nullopt;
    config.frame_length_flag = flag != 0U;
    if (!bits.read(1U, flag)) return std::nullopt;
    config.depends_on_core_coder = flag != 0U;
    if (config.depends_on_core_coder) {
        std::uint32_t delay{};
        if (!bits.read(14U, delay)) return std::nullopt;
    }
    if (!bits.read(1U, flag)) return std::nullopt;
    config.extension_flag = flag != 0U;
    return config;
}
}
