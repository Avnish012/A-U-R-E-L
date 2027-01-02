#include "aurel/codec/aac_scalefactor_data.hpp"
#include "aurel/codec/aac_scalefactor_huffman.hpp"
#include <cstdint>

namespace aurel::codec {
namespace {
constexpr std::int32_t kNoiseOffset = 90;
constexpr std::int32_t kNoisePcmOffset = 256;
constexpr std::uint8_t kZeroCodebook = 0U;
constexpr std::uint8_t kNoiseCodebook = 13U;
constexpr std::uint8_t kIntensityCodebook = 14U;
constexpr std::uint8_t kIntensityCodebook2 = 15U;
}

AacScalefactorDataResult parse_aac_lc_scalefactor_data(
    AacBitReader& bits,
    const AacSectionData& sections,
    std::uint8_t global_gain) noexcept {
    AacScalefactorDataResult result{};
    if (sections.window_group_count == 0U ||
        sections.window_group_count > 8U ||
        sections.max_sfb > 64U) {
        result.status = AacScalefactorDataStatus::invalid_section_data;
        return result;
    }

    result.data.window_group_count = sections.window_group_count;
    result.data.max_sfb = sections.max_sfb;

    std::int32_t last_scalefactor = global_gain;
    std::int32_t last_noise_energy =
        static_cast<std::int32_t>(global_gain) - kNoiseOffset;
    std::int32_t last_intensity_position = 0;
    bool first_noise_band = true;

    for (unsigned group = 0; group < sections.window_group_count; ++group) {
        for (unsigned sfb = 0; sfb < sections.max_sfb; ++sfb) {
            const std::uint8_t codebook = sections.codebooks[group][sfb];
            if (codebook == kZeroCodebook) {
                continue;
            }
            if (codebook == 12U || codebook > kIntensityCodebook2) {
                result.status = AacScalefactorDataStatus::invalid_codebook;
                return result;
            }

            if (codebook == kNoiseCodebook) {
                std::int32_t delta{};
                if (first_noise_band) {
                    std::uint32_t noise_pcm{};
                    if (!bits.read_bits(9U, noise_pcm)) {
                        result.status = AacScalefactorDataStatus::truncated;
                        return result;
                    }
                    delta = static_cast<std::int32_t>(noise_pcm) - kNoisePcmOffset;
                    first_noise_band = false;
                } else {
                    const auto decoded = decode_aac_scalefactor_huffman(bits);
                    if (decoded.status == AacScalefactorHuffmanStatus::truncated) {
                        result.status = AacScalefactorDataStatus::truncated;
                        return result;
                    }
                    if (decoded.status != AacScalefactorHuffmanStatus::success) {
                        result.status = AacScalefactorDataStatus::invalid_section_data;
                        return result;
                    }
                    delta = decoded.delta;
                }
                last_noise_energy += delta;
                result.data.noise_energies[group][sfb] =
                    static_cast<std::int16_t>(last_noise_energy);
                result.data.has_noise = true;
                continue;
            }

            if (codebook == kIntensityCodebook ||
                codebook == kIntensityCodebook2) {
                const auto decoded = decode_aac_scalefactor_huffman(bits);
                if (decoded.status == AacScalefactorHuffmanStatus::truncated) {
                    result.status = AacScalefactorDataStatus::truncated;
                    return result;
                }
                if (decoded.status != AacScalefactorHuffmanStatus::success) {
                    result.status = AacScalefactorDataStatus::invalid_section_data;
                    return result;
                }
                last_intensity_position += decoded.delta;
                if (last_intensity_position < -32768 ||
                    last_intensity_position > 32767) {
                    result.status = AacScalefactorDataStatus::invalid_section_data;
                    return result;
                }
                result.data.intensity_positions[group][sfb] =
                    static_cast<std::int16_t>(last_intensity_position);
                result.data.has_intensity = true;
                continue;
            }

            const auto decoded = decode_aac_scalefactor_huffman(bits);
            if (decoded.status == AacScalefactorHuffmanStatus::truncated) {
                result.status = AacScalefactorDataStatus::truncated;
                return result;
            }
            if (decoded.status != AacScalefactorHuffmanStatus::success) {
                result.status = AacScalefactorDataStatus::invalid_section_data;
                return result;
            }
            last_scalefactor += decoded.delta;
            if (last_scalefactor < 0 || last_scalefactor > 255) {
                result.status = AacScalefactorDataStatus::scalefactor_out_of_range;
                return result;
            }
            result.data.scalefactors[group][sfb] =
                static_cast<std::uint8_t>(last_scalefactor);
        }
    }

    result.status = AacScalefactorDataStatus::success;
    return result;
}
}
