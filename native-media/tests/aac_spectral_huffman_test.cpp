#include "aurel/codec/aac_spectral_huffman.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
namespace { int fail(int code) { std::fprintf(stderr, "AAC spectral Huffman test failed at check %d\\n", code); return code; } }
int main() {
    using namespace aurel::codec;
    const std::array<std::uint8_t,2> zero_bits{0x00U,0x00U};
    AacBitReader zero_reader(zero_bits);
    const auto zero=decode_aac_spectral_huffman(zero_reader,1U);
    if (zero.status!=AacSpectralHuffmanStatus::success ||
        zero.tuple.values != std::array<std::int16_t,4>{0,0,0,0} ||
        zero_reader.bit_position()!=1U) return fail(1);

    const std::array<std::uint8_t,2> negative_bits{0xFFU,0x00U};
    AacBitReader negative_reader(negative_bits);
    const auto negative=decode_aac_spectral_huffman(negative_reader,1U);
    if (negative.status!=AacSpectralHuffmanStatus::success ||
        negative.tuple.values != std::array<std::int16_t,4>{-1,-1,-1,-1} ||
        negative_reader.bit_position()!=11U) return fail(2);

    const std::array<std::uint8_t,2> positive_bits{0xFEU,0x80U};
    AacBitReader positive_reader(positive_bits);
    const auto positive=decode_aac_spectral_huffman(positive_reader,1U);
    if (positive.status!=AacSpectralHuffmanStatus::success ||
        positive.tuple.values != std::array<std::int16_t,4>{1,1,1,1} ||
        positive_reader.bit_position()!=11U) return fail(3);

    const std::array<std::uint8_t,1> partial_bits{0xFFU};
    AacBitReader truncated_reader(partial_bits);
    if (decode_aac_spectral_huffman(truncated_reader,1U).status!=
        AacSpectralHuffmanStatus::truncated ||
        truncated_reader.bit_position()!=0U) return fail(4);

    const std::array<std::uint8_t,1> book2_zero_bits{0x00U};
    AacBitReader book2_zero_reader(book2_zero_bits);
    const auto book2_zero=decode_aac_spectral_huffman(book2_zero_reader,2U);
    if (book2_zero.status!=AacSpectralHuffmanStatus::success ||
        book2_zero.tuple.values != std::array<std::int16_t,4>{0,0,0,0} ||
        book2_zero_reader.bit_position()!=3U) return fail(5);

    const std::array<std::uint8_t,1> book3_zero_bits{0x00U};
    AacBitReader book3_zero_reader(book3_zero_bits);
    const auto book3_zero=decode_aac_spectral_huffman(book3_zero_reader,3U);
    if (book3_zero.status!=AacSpectralHuffmanStatus::success ||
        book3_zero.tuple.values != std::array<std::int16_t,4>{0,0,0,0} ||
        book3_zero_reader.bit_position()!=1U) return fail(6);

    const std::array<std::uint8_t,1> book3_signed_bits{0x90U};
    AacBitReader book3_signed_reader(book3_signed_bits);
    const auto book3_signed=decode_aac_spectral_huffman(book3_signed_reader,3U);
    if (book3_signed.status!=AacSpectralHuffmanStatus::success ||
        book3_signed.tuple.values != std::array<std::int16_t,4>{0,0,0,1} ||
        book3_signed_reader.bit_position()!=5U) return fail(7);

    const std::array<std::uint8_t,1> book4_zero_bits{0x70U};
    AacBitReader book4_zero_reader(book4_zero_bits);
    const auto book4_zero=decode_aac_spectral_huffman(book4_zero_reader,4U);
    if (book4_zero.status!=AacSpectralHuffmanStatus::success ||
        book4_zero.tuple.values != std::array<std::int16_t,4>{0,0,0,0} ||
        book4_zero_reader.bit_position()!=4U) return fail(8);

    const std::array<std::uint8_t,1> book4_positive_bits{0x10U};
    AacBitReader book4_positive_reader(book4_positive_bits);
    const auto book4_positive=decode_aac_spectral_huffman(book4_positive_reader,4U);
    if (book4_positive.status!=AacSpectralHuffmanStatus::success ||
        book4_positive.tuple.values != std::array<std::int16_t,4>{0,1,1,1} ||
        book4_positive_reader.bit_position()!=7U) return fail(9);

    AacBitReader unsupported_reader(zero_bits);
    if (decode_aac_spectral_huffman(unsupported_reader,12U).status!=
        AacSpectralHuffmanStatus::unsupported_codebook ||
        unsupported_reader.bit_position()!=0U) return fail(10);

    const std::array<std::uint8_t,1> book5_zero_bits{0x00U};
    AacBitReader book5_zero_reader(book5_zero_bits);
    const auto book5_zero=decode_aac_spectral_huffman(book5_zero_reader,5U);
    if (book5_zero.status!=AacSpectralHuffmanStatus::success ||
        book5_zero.tuple.values != std::array<std::int16_t,4>{0,0,0,0} ||
        book5_zero_reader.bit_position()!=1U) return fail(11);

    const std::array<std::uint8_t,1> book6_zero_bits{0x00U};
    AacBitReader book6_zero_reader(book6_zero_bits);
    const auto book6_zero=decode_aac_spectral_huffman(book6_zero_reader,6U);
    if (book6_zero.status!=AacSpectralHuffmanStatus::success ||
        book6_zero.tuple.values != std::array<std::int16_t,4>{0,0,0,0} ||
        book6_zero_reader.bit_position()!=4U) return fail(12);
    const std::array<std::uint8_t,1> book7_zero_bits{0x00U};
    AacBitReader book7_zero_reader(book7_zero_bits);
    const auto book7_zero=decode_aac_spectral_huffman(book7_zero_reader,7U);
    if (book7_zero.status!=AacSpectralHuffmanStatus::success ||
        book7_zero.tuple.values != std::array<std::int16_t,4>{0,0,0,0} ||
        book7_zero_reader.bit_position()!=1U) return fail(13);

    const std::array<std::uint8_t,1> book7_negative_bits{0x90U};
    AacBitReader book7_negative_reader(book7_negative_bits);
    const auto book7_negative=decode_aac_spectral_huffman(book7_negative_reader,7U);
    if (book7_negative.status!=AacSpectralHuffmanStatus::success ||
        book7_negative.tuple.values != std::array<std::int16_t,4>{-1,0,0,0} ||
        book7_negative_reader.bit_position()!=4U) return fail(14);

    const std::array<std::uint8_t,1> book7_truncated_bits{0xFFU};
    AacBitReader book7_truncated_reader(book7_truncated_bits);
    if (decode_aac_spectral_huffman(book7_truncated_reader,7U).status!=
        AacSpectralHuffmanStatus::truncated ||
        book7_truncated_reader.bit_position()!=0U) return fail(15);

    const std::array<std::uint8_t,1> book8_zero_bits{0x70U};\n    AacBitReader book8_zero_reader(book8_zero_bits);\n    const auto book8_zero=decode_aac_spectral_huffman(book8_zero_reader,8U);\n    if (book8_zero.status!=AacSpectralHuffmanStatus::success ||\n        book8_zero.tuple.values != std::array<std::int16_t,4>{0,0,0,0} ||\n        book8_zero_reader.bit_position()!=5U) return fail(16);\n\n    return 0;
}
