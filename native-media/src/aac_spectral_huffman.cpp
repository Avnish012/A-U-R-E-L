#include "aurel/codec/aac_spectral_huffman.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace aurel::codec {
namespace {
struct Entry { std::uint16_t code; std::uint8_t length; std::uint8_t index; };
// ISO/IEC 13818-7:2004, Annex A, Table A.2 (spectral codebook 1).
constexpr std::array<Entry, 81> kCodebook1{{
    {0x7f8,11,0}, {0x1f1,9,1}, {0x7fd,11,2}, {0x3f5,10,3},
    {0x068,7,4}, {0x3f0,10,5}, {0x7f7,11,6}, {0x1ec,9,7},
    {0x7f5,11,8}, {0x3f1,10,9}, {0x072,7,10}, {0x3f4,10,11},
    {0x074,7,12}, {0x011,5,13}, {0x076,7,14}, {0x1eb,9,15},
    {0x06c,7,16}, {0x3f6,10,17}, {0x7fc,11,18}, {0x1e1,9,19},
    {0x7f1,11,20}, {0x1f0,9,21}, {0x061,7,22}, {0x1f6,9,23},
    {0x7f2,11,24}, {0x1ea,9,25}, {0x7fb,11,26}, {0x1f2,9,27},
    {0x069,7,28}, {0x1ed,9,29}, {0x077,7,30}, {0x017,5,31},
    {0x06f,7,32}, {0x1e6,9,33}, {0x064,7,34}, {0x1e5,9,35},
    {0x067,7,36}, {0x015,5,37}, {0x062,7,38}, {0x012,5,39},
    {0x000,1,40}, {0x014,5,41}, {0x065,7,42}, {0x016,5,43},
    {0x06d,7,44}, {0x1e9,9,45}, {0x063,7,46}, {0x1e4,9,47},
    {0x06b,7,48}, {0x013,5,49}, {0x071,7,50}, {0x1e3,9,51},
    {0x070,7,52}, {0x1f3,9,53}, {0x7fe,11,54}, {0x1e7,9,55},
    {0x7f3,11,56}, {0x1ef,9,57}, {0x060,7,58}, {0x1ee,9,59},
    {0x7f0,11,60}, {0x1e2,9,61}, {0x7fa,11,62}, {0x3f3,10,63},
    {0x06a,7,64}, {0x1e8,9,65}, {0x075,7,66}, {0x010,5,67},
    {0x073,7,68}, {0x1f4,9,69}, {0x06e,7,70}, {0x3f7,10,71},
    {0x7f6,11,72}, {0x1e0,9,73}, {0x7f9,11,74}, {0x3f2,10,75},
    {0x066,7,76}, {0x1f5,9,77}, {0x7ff,11,78}, {0x1f7,9,79},
    {0x7f4,11,80}
}};
constexpr bool valid_table() noexcept {
    for (std::size_t i=0;i<kCodebook1.size();++i) {
        const auto& a=kCodebook1[i];
        if (a.index != i || a.length == 0U || a.length > 11U ||
            a.code >= (1U << a.length)) return false;
        for (std::size_t j=i+1;j<kCodebook1.size();++j) {
            const auto& b=kCodebook1[j];
            if (a.length <= b.length &&
                (b.code >> (b.length-a.length)) == a.code) return false;
            if (b.length < a.length &&
                (a.code >> (a.length-b.length)) == b.code) return false;
        }
    }
    return true;
}
static_assert(valid_table(), "AAC spectral codebook 1 must be prefix-free");
}
AacSpectralHuffmanResult decode_aac_spectral_huffman(
    AacBitReader& bits, std::uint8_t codebook) noexcept {
    if (codebook != 1U) return {AacSpectralHuffmanStatus::unsupported_codebook, {}};
    // Decode against a copy so a truncated/invalid symbol never consumes
    // part of the caller's bitstream. Commit the cursor only on success.
    AacBitReader candidate = bits;
    std::uint32_t code=0U;
    for (std::uint8_t length=1U; length<=11U; ++length) {
        std::uint32_t bit{};
        if (!candidate.read_bits(1U, bit))
            return {AacSpectralHuffmanStatus::truncated, {}};
        code=(code<<1U)|bit;
        for (const auto& entry:kCodebook1) {
            if (entry.length != length || entry.code != code) continue;
            std::uint32_t index=entry.index;
            AacSpectralTuple tuple{};
            for (int component=3; component>=0; --component) {
                const auto digit=index%3U;
                tuple.values[static_cast<std::size_t>(component)] =
                    static_cast<std::int16_t>(static_cast<int>(digit)-1);
                index/=3U;
            }
            bits = candidate;
            return {AacSpectralHuffmanStatus::success, tuple};
        }
    }
    return {AacSpectralHuffmanStatus::invalid_codeword, {}};
}
}
