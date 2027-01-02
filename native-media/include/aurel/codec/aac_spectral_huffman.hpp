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
// AAC spectral codebooks 1 and 2: signed 4-tuples with coefficient values -1..1.
// Other spectral codebooks are deliberately reported as unsupported until
// their normative tables and escape/sign handling are implemented.
[[nodiscard]] AacSpectralHuffmanResult
decode_aac_spectral_huffman(AacBitReader& bits, std::uint8_t codebook) noexcept;
}
