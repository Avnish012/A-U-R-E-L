#pragma once
#include <cstdint>
#include "aurel/codec/aac_bit_reader.hpp"
namespace aurel::codec {
enum class AacScalefactorHuffmanStatus { success, truncated, invalid_codeword };
struct AacScalefactorHuffmanResult { AacScalefactorHuffmanStatus status{AacScalefactorHuffmanStatus::truncated}; std::int8_t delta{}; };
[[nodiscard]] AacScalefactorHuffmanResult decode_aac_scalefactor_huffman(AacBitReader& bits) noexcept;
}
