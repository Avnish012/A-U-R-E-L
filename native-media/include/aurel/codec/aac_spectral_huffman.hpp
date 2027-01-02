#pragma once
#include <array>
#include <cstdint>
#include "aurel/codec/aac_bit_reader.hpp"

namespace aurel::codec {
enum class AacSpectralHuffmanStatus { success, truncated, invalid_codeword, unsupported_codebook };
struct AacSpectralTuple {
    std::array<std::int16_t, 4> values{};
};
struct AacSpectralHuffmanResult {
    AacSpectralHuffmanStatus status{AacSpectralHuffmanStatus::truncated};
    AacSpectralTuple tuple{};
};
// AAC spectral codebooks 1–2: signed 4-tuples; 3–4: unsigned 4-tuples;
// 5–6: signed pairs; 7–8: unsigned pairs. Codebooks 9–11 are not yet implemented.
[[nodiscard]] AacSpectralHuffmanResult
decode_aac_spectral_huffman(AacBitReader& bits, std::uint8_t codebook) noexcept;
}
