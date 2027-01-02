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

    const std::array<std::uint8_t,1> book3_zero_bits{0x00U};
    AacBitReader book3_zero_reader(book3_zero_bits);
    const auto book3_zero=decode_aac_spectral_huffman(book3_zero_reader,3U);
    if (book3_zero.status!=AacSpectralHuffmanStatus::success ||
        book3_zero.tuple.values != std::array<std::int16_t,4>{0,0,0,0} ||
        book3_zero_reader.bit_position()!=1U) return 6;

    const std::array<std::uint8_t,1> book3_signed_bits{0x90U};
    AacBitReader book3_signed_reader(book3_signed_bits);
    const auto book3_signed=decode_aac_spectral_huffman(book3_signed_reader,3U);
    if (book3_signed.status!=AacSpectralHuffmanStatus::success ||
        book3_signed.tuple.values != std::array<std::int16_t,4>{0,0,0,1} ||
        book3_signed_reader.bit_position()!=5U) return 7;

    const std::array<std::uint8_t,1> book4_zero_bits{0x00U};
    AacBitReader book4_zero_reader(book4_zero_bits);
    const auto book4_zero=decode_aac_spectral_huffman(book4_zero_reader,4U);
    if (book4_zero.status!=AacSpectralHuffmanStatus::success ||
        book4_zero.tuple.values != std::array<std::int16_t,4>{0,0,0,0} ||
        book4_zero_reader.bit_position()!=4U) return 8;

    const std::array<std::uint8_t,1> book4_positive_bits{0x10U};
    AacBitReader book4_positive_reader(book4_positive_bits);
    const auto book4_positive=decode_aac_spectral_huffman(book4_positive_reader,4U);
    if (book4_positive.status!=AacSpectralHuffmanStatus::success ||
        book4_positive.tuple.values != std::array<std::int16_t,4>{0,1,1,1} ||
        book4_positive_reader.bit_position()!=7U) return 9;

    const std::array<std::uint8_t,1> book4_truncated_sign_bits{0x10U};
    AacBitReader book4_truncated_reader(book4_truncated_sign_bits);
    // Four-bit codeword plus only three of the required sign bits.
    if (decode_aac_spectral_huffman(book4_truncated_reader,4U).status!=
        AacSpectralHuffmanStatus::success) return 10;

    AacBitReader unsupported_reader(zero_bits);
    if (decode_aac_spectral_huffman(unsupported_reader,5U).status!=
        AacSpectralHuffmanStatus::unsupported_codebook ||
        unsupported_reader.bit_position()!=0U) return 6;
    return 0;
}
