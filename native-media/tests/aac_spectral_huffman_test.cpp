#include "aurel/codec/aac_spectral_huffman.hpp"
#include <array>
#include <cstdint>
int main() {
    using namespace aurel::codec;
    const std::array<std::uint8_t,2> zero_bits{0x00U,0x00U};
    AacBitReader zero_reader(zero_bits);
    const auto zero=decode_aac_spectral_huffman(zero_reader,1U);
    if (zero.status!=AacSpectralHuffmanStatus::success ||
        zero.tuple.values != std::array<std::int16_t,4>{0,0,0,0} ||
        zero_reader.bit_position()!=1U) return 1;

    const std::array<std::uint8_t,2> negative_bits{0xFFU,0x00U};
    AacBitReader negative_reader(negative_bits);
    const auto negative=decode_aac_spectral_huffman(negative_reader,1U);
    if (negative.status!=AacSpectralHuffmanStatus::success ||
        negative.tuple.values != std::array<std::int16_t,4>{-1,-1,-1,-1} ||
        negative_reader.bit_position()!=11U) return 2;

    const std::array<std::uint8_t,2> positive_bits{0xFEU,0x80U};
    AacBitReader positive_reader(positive_bits);
    const auto positive=decode_aac_spectral_huffman(positive_reader,1U);
    if (positive.status!=AacSpectralHuffmanStatus::success ||
        positive.tuple.values != std::array<std::int16_t,4>{1,1,1,1} ||
        positive_reader.bit_position()!=11U) return 3;

    const std::array<std::uint8_t,1> partial_bits{0xFFU};
    AacBitReader truncated_reader(partial_bits);
    if (decode_aac_spectral_huffman(truncated_reader,1U).status!=
        AacSpectralHuffmanStatus::truncated ||
        truncated_reader.bit_position()!=0U) return 4;

    const std::array<std::uint8_t,1> book2_zero_bits{0x00U};
    AacBitReader book2_zero_reader(book2_zero_bits);
    const auto book2_zero=decode_aac_spectral_huffman(book2_zero_reader,2U);
    if (book2_zero.status!=AacSpectralHuffmanStatus::success ||
        book2_zero.tuple.values != std::array<std::int16_t,4>{0,0,0,0} ||
        book2_zero_reader.bit_position()!=3U) return 5;

    AacBitReader unsupported_reader(zero_bits);
    if (decode_aac_spectral_huffman(unsupported_reader,2U).status!=
        AacSpectralHuffmanStatus::unsupported_codebook ||
        unsupported_reader.bit_position()!=0U) return 6;
    return 0;
}
