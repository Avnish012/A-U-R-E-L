#include "aurel/codec/aac_spectral_huffman.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace aurel::codec {
namespace {
struct Entry { std::uint16_t code; std::uint8_t length; std::uint8_t index; };
// ISO/IEC 13818-7:2004, Annex A, Tables A.2 and A.3.
constexpr std::array<Entry, 81> kCodebook1{{
    {0x7f8,11,0},
    {0x1f1,9,1},
    {0x7fd,11,2},
    {0x3f5,10,3},
    {0x68,7,4},
    {0x3f0,10,5},
    {0x7f7,11,6},
    {0x1ec,9,7},
    {0x7f5,11,8},
    {0x3f1,10,9},
    {0x72,7,10},
    {0x3f4,10,11},
    {0x74,7,12},
    {0x11,5,13},
    {0x76,7,14},
    {0x1eb,9,15},
    {0x6c,7,16},
    {0x3f6,10,17},
    {0x7fc,11,18},
    {0x1e1,9,19},
    {0x7f1,11,20},
    {0x1f0,9,21},
    {0x61,7,22},
    {0x1f6,9,23},
    {0x7f2,11,24},
    {0x1ea,9,25},
    {0x7fb,11,26},
    {0x1f2,9,27},
    {0x69,7,28},
    {0x1ed,9,29},
    {0x77,7,30},
    {0x17,5,31},
    {0x6f,7,32},
    {0x1e6,9,33},
    {0x64,7,34},
    {0x1e5,9,35},
    {0x67,7,36},
    {0x15,5,37},
    {0x62,7,38},
    {0x12,5,39},
    {0x0,1,40},
    {0x14,5,41},
    {0x65,7,42},
    {0x16,5,43},
    {0x6d,7,44},
    {0x1e9,9,45},
    {0x63,7,46},
    {0x1e4,9,47},
    {0x6b,7,48},
    {0x13,5,49},
    {0x71,7,50},
    {0x1e3,9,51},
    {0x70,7,52},
    {0x1f3,9,53},
    {0x7fe,11,54},
    {0x1e7,9,55},
    {0x7f3,11,56},
    {0x1ef,9,57},
    {0x60,7,58},
    {0x1ee,9,59},
    {0x7f0,11,60},
    {0x1e2,9,61},
    {0x7fa,11,62},
    {0x3f3,10,63},
    {0x6a,7,64},
    {0x1e8,9,65},
    {0x75,7,66},
    {0x10,5,67},
    {0x73,7,68},
    {0x1f4,9,69},
    {0x6e,7,70},
    {0x3f7,10,71},
    {0x7f6,11,72},
    {0x1e0,9,73},
    {0x7f9,11,74},
    {0x3f2,10,75},
    {0x66,7,76},
    {0x1f5,9,77},
    {0x7ff,11,78},
    {0x1f7,9,79},
    {0x7f4,11,80}
}};
constexpr std::array<Entry, 81> kCodebook2{{
    {0x1f3,9,0},
    {0x6f,7,1},
    {0x1fd,9,2},
    {0xeb,8,3},
    {0x23,6,4},
    {0xea,8,5},
    {0x1f7,9,6},
    {0xe8,8,7},
    {0x1fa,9,8},
    {0xf2,8,9},
    {0x2d,6,10},
    {0x70,7,11},
    {0x20,6,12},
    {0x6,5,13},
    {0x2b,6,14},
    {0x6e,7,15},
    {0x28,6,16},
    {0xe9,8,17},
    {0x1f9,9,18},
    {0x66,7,19},
    {0xf8,8,20},
    {0xe7,8,21},
    {0x1b,6,22},
    {0xf1,8,23},
    {0x1f4,9,24},
    {0x6b,7,25},
    {0x1f5,9,26},
    {0xec,8,27},
    {0x2a,6,28},
    {0x6c,7,29},
    {0x2c,6,30},
    {0xa,5,31},
    {0x27,6,32},
    {0x67,7,33},
    {0x1a,6,34},
    {0xf5,8,35},
    {0x24,6,36},
    {0x8,5,37},
    {0x1f,6,38},
    {0x9,5,39},
    {0x0,3,40},
    {0x7,5,41},
    {0x1d,6,42},
    {0xb,5,43},
    {0x30,6,44},
    {0xef,8,45},
    {0x1c,6,46},
    {0x64,7,47},
    {0x1e,6,48},
    {0xc,5,49},
    {0x29,6,50},
    {0xf3,8,51},
    {0x2f,6,52},
    {0xf0,8,53},
    {0x1fc,9,54},
    {0x71,7,55},
    {0x1f2,9,56},
    {0xf4,8,57},
    {0x21,6,58},
    {0xe6,8,59},
    {0xf7,8,60},
    {0x68,7,61},
    {0x1f8,9,62},
    {0xee,8,63},
    {0x22,6,64},
    {0x65,7,65},
    {0x31,6,66},
    {0x2,4,67},
    {0x26,6,68},
    {0xed,8,69},
    {0x25,6,70},
    {0x6a,7,71},
    {0x1fb,9,72},
    {0x72,7,73},
    {0x1fe,9,74},
    {0x69,7,75},
    {0x2e,6,76},
    {0xf6,8,77},
    {0x1ff,9,78},
    {0x6d,7,79},
    {0x1f6,9,80}
}};
constexpr std::array<Entry, 81> kCodebook3{{
    {0x0,1,0},
    {0x9,4,1},
    {0xef,8,2},
    {0xb,4,3},
    {0x19,5,4},
    {0xf0,8,5},
    {0x1eb,9,6},
    {0x1e6,9,7},
    {0x3f2,10,8},
    {0xa,4,9},
    {0x35,6,10},
    {0x1ef,9,11},
    {0x34,6,12},
    {0x37,6,13},
    {0x1e9,9,14},
    {0x1ed,9,15},
    {0x1e7,9,16},
    {0x3f3,10,17},
    {0x1ee,9,18},
    {0x3ed,10,19},
    {0x1ffa,13,20},
    {0x1ec,9,21},
    {0x1f2,9,22},
    {0x7f9,11,23},
    {0x7f8,11,24},
    {0x3f8,10,25},
    {0xff8,12,26},
    {0x8,4,27},
    {0x38,6,28},
    {0x3f6,10,29},
    {0x36,6,30},
    {0x75,7,31},
    {0x3f1,10,32},
    {0x3eb,10,33},
    {0x3ec,10,34},
    {0xff4,12,35},
    {0x18,5,36},
    {0x76,7,37},
    {0x7f4,11,38},
    {0x39,6,39},
    {0x74,7,40},
    {0x3ef,10,41},
    {0x1f3,9,42},
    {0x1f4,9,43},
    {0x7f6,11,44},
    {0x1e8,9,45},
    {0x3ea,10,46},
    {0x1ffc,13,47},
    {0xf2,8,48},
    {0x1f1,9,49},
    {0xffb,12,50},
    {0x3f5,10,51},
    {0x7f3,11,52},
    {0xffc,12,53},
    {0xee,8,54},
    {0x3f7,10,55},
    {0x7ffe,15,56},
    {0x1f0,9,57},
    {0x7f5,11,58},
    {0x7ffd,15,59},
    {0x1ffb,13,60},
    {0x3ffa,14,61},
    {0xffff,16,62},
    {0xf1,8,63},
    {0x3f0,10,64},
    {0x3ffc,14,65},
    {0x1ea,9,66},
    {0x3ee,10,67},
    {0x3ffb,14,68},
    {0xff6,12,69},
    {0xffa,12,70},
    {0x7ffc,15,71},
    {0x7f2,11,72},
    {0xff5,12,73},
    {0xfffe,16,74},
    {0x3f4,10,75},
    {0x7f7,11,76},
    {0x7ffb,15,77},
    {0xff7,12,78},
    {0xff9,12,79},
    {0x7ffa,15,80}
}};

// ISO/IEC 13818-7:2004, Annex A, Table A.5 (unsigned quadruplets).
constexpr std::array<Entry, 81> kCodebook4{{
    {0x7,4,0},{0x16,5,1},{0xf6,8,2},{0x18,5,3},{0x8,4,4},
    {0xef,8,5},{0x1ef,9,6},{0xf3,8,7},{0x7f8,11,8},{0x19,5,9},
    {0x17,5,10},{0xed,8,11},{0x15,5,12},{0x1,4,13},{0xe2,8,14},
    {0xf0,8,15},{0x70,7,16},{0x3f0,10,17},{0x1ee,9,18},{0xf1,8,19},
    {0x7fa,11,20},{0xee,8,21},{0xe4,8,22},{0x3f2,10,23},{0x7f6,11,24},
    {0x3ef,10,25},{0x7fd,11,26},{0x5,4,27},{0x14,5,28},{0xf2,8,29},
    {0x9,4,30},{0x4,4,31},{0xe5,8,32},{0xf4,8,33},{0xe8,8,34},
    {0x3f4,10,35},{0x6,4,36},{0x2,4,37},{0xe7,8,38},{0x3,4,39},
    {0x0,4,40},{0x6b,7,41},{0xe3,8,42},{0x69,7,43},{0x1f3,9,44},
    {0xeb,8,45},{0xe6,8,46},{0x3f6,10,47},{0x6e,7,48},{0x6a,7,49},
    {0x1f4,9,50},{0x3ec,10,51},{0x1f0,9,52},{0x3f9,10,53},{0xf5,8,54},
    {0xec,8,55},{0x7fb,11,56},{0xea,8,57},{0x6f,7,58},{0x3f7,10,59},
    {0x7f9,11,60},{0x3f3,10,61},{0xfff,12,62},{0xe9,8,63},{0x6d,7,64},
    {0x3f8,10,65},{0x6c,7,66},{0x68,7,67},{0x1f5,9,68},{0x3ee,10,69},
    {0x1f2,9,70},{0x7f4,11,71},{0x7f7,11,72},{0x3f1,10,73},{0xffe,12,74},
    {0x3ed,10,75},{0x1f1,9,76},{0x7f5,11,77},{0x7fe,11,78},{0x3f5,10,79},
    {0x7fc,11,80}
}};


// ISO/IEC 13818-7:2004 Annex A, Tables A.6 and A.7 (signed pairs).
constexpr std::array<Entry,81> kCodebook5{{
    {0x1fff,13,0},
    {0xff7,12,1},
    {0x7f4,11,2},
    {0x7e8,11,3},
    {0x3f1,10,4},
    {0x7ee,11,5},
    {0x7f9,11,6},
    {0xff8,12,7},
    {0x1ffd,13,8},
    {0xffd,12,9},
    {0x7f1,11,10},
    {0x3e8,10,11},
    {0x1e8,9,12},
    {0xf0,8,13},
    {0x1ec,9,14},
    {0x3ee,10,15},
    {0x7f2,11,16},
    {0xffa,12,17},
    {0xff4,12,18},
    {0x3ef,10,19},
    {0x1f2,9,20},
    {0xe8,8,21},
    {0x70,7,22},
    {0xec,8,23},
    {0x1f0,9,24},
    {0x3ea,10,25},
    {0x7f3,11,26},
    {0x7eb,11,27},
    {0x1eb,9,28},
    {0xea,8,29},
    {0x1a,5,30},
    {0x8,4,31},
    {0x19,5,32},
    {0xee,8,33},
    {0x1ef,9,34},
    {0x7ed,11,35},
    {0x3f0,10,36},
    {0xf2,8,37},
    {0x73,7,38},
    {0xb,4,39},
    {0x0,1,40},
    {0xa,4,41},
    {0x71,7,42},
    {0xf3,8,43},
    {0x7e9,11,44},
    {0x7ef,11,45},
    {0x1ee,9,46},
    {0xef,8,47},
    {0x18,5,48},
    {0x9,4,49},
    {0x1b,5,50},
    {0xeb,8,51},
    {0x1e9,9,52},
    {0x7ec,11,53},
    {0x7f6,11,54},
    {0x3eb,10,55},
    {0x1f3,9,56},
    {0xed,8,57},
    {0x72,7,58},
    {0xe9,8,59},
    {0x1f1,9,60},
    {0x3ed,10,61},
    {0x7f7,11,62},
    {0xff6,12,63},
    {0x7f0,11,64},
    {0x3e9,10,65},
    {0x1ed,9,66},
    {0xf1,8,67},
    {0x1ea,9,68},
    {0x3ec,10,69},
    {0x7f8,11,70},
    {0xff9,12,71},
    {0x1ffc,13,72},
    {0xffc,12,73},
    {0xff5,12,74},
    {0x7ea,11,75},
    {0x3f3,10,76},
    {0x3f2,10,77},
    {0x7f5,11,78},
    {0xffb,12,79},
    {0x1ffe,13,80}
}};
constexpr std::array<Entry,81> kCodebook6{{
    {0x7fe,11,0},
    {0x3fd,10,1},
    {0x1f1,9,2},
    {0x1eb,9,3},
    {0x1f4,9,4},
    {0x1ea,9,5},
    {0x1f0,9,6},
    {0x3fc,10,7},
    {0x7fd,11,8},
    {0x3f6,10,9},
    {0x1e5,9,10},
    {0xea,8,11},
    {0x6c,7,12},
    {0x71,7,13},
    {0x68,7,14},
    {0xf0,8,15},
    {0x1e6,9,16},
    {0x3f7,10,17},
    {0x1f3,9,18},
    {0xef,8,19},
    {0x32,6,20},
    {0x27,6,21},
    {0x28,6,22},
    {0x26,6,23},
    {0x31,6,24},
    {0xeb,8,25},
    {0x1f7,9,26},
    {0x1e8,9,27},
    {0x6f,7,28},
    {0x2e,6,29},
    {0x8,4,30},
    {0x4,4,31},
    {0x6,4,32},
    {0x29,6,33},
    {0x6b,7,34},
    {0x1ee,9,35},
    {0x1ef,9,36},
    {0x72,7,37},
    {0x2d,6,38},
    {0x2,4,39},
    {0x0,4,40},
    {0x3,4,41},
    {0x2f,6,42},
    {0x73,7,43},
    {0x1fa,9,44},
    {0x1e7,9,45},
    {0x6e,7,46},
    {0x2b,6,47},
    {0x7,4,48},
    {0x1,4,49},
    {0x5,4,50},
    {0x2c,6,51},
    {0x6d,7,52},
    {0x1ec,9,53},
    {0x1f9,9,54},
    {0xee,8,55},
    {0x30,6,56},
    {0x24,6,57},
    {0x2a,6,58},
    {0x25,6,59},
    {0x33,6,60},
    {0xec,8,61},
    {0x1f2,9,62},
    {0x3f8,10,63},
    {0x1e4,9,64},
    {0xed,8,65},
    {0x6a,7,66},
    {0x70,7,67},
    {0x69,7,68},
    {0x74,7,69},
    {0xf1,8,70},
    {0x3fa,10,71},
    {0x7ff,11,72},
    {0x3f9,10,73},
    {0x1f6,9,74},
    {0x1ed,9,75},
    {0x1f8,9,76},
    {0x1e9,9,77},
    {0x1f5,9,78},
    {0x3fb,10,79},
    {0x7fc,11,80}
}};

// ISO/IEC 13818-7:2004 Annex A, Table A.8 (unsigned pairs, LAV=7).
// Index packs the first coefficient in the low 3 bits and the second in the high 3 bits.
constexpr std::array<Entry,64> kCodebook7{{
    {0x0,1,0},
    {0x4,3,8},
    {0x5,3,1},
    {0xC,4,9},
    {0x34,6,17},
    {0x35,6,10},
    {0x36,6,16},
    {0x37,6,2},
    {0x70,7,25},
    {0x71,7,11},
    {0x72,7,18},
    {0x73,7,24},
    {0x74,7,3},
    {0xEA,8,19},
    {0xEB,8,26},
    {0xEC,8,12},
    {0xED,8,33},
    {0xEE,8,13},
    {0xEF,8,41},
    {0xF0,8,27},
    {0xF1,8,20},
    {0xF2,8,4},
    {0xF3,8,32},
    {0x1E8,9,34},
    {0x1E9,9,21},
    {0x1EA,9,42},
    {0x1EB,9,5},
    {0x1EC,9,49},
    {0x1ED,9,40},
    {0x1EE,9,14},
    {0x1EF,9,35},
    {0x1F0,9,29},
    {0x1F1,9,28},
    {0x1F2,9,43},
    {0x1F3,9,22},
    {0x1F4,9,50},
    {0x1F5,9,15},
    {0x3EC,10,30},
    {0x3ED,10,6},
    {0x3EE,10,48},
    {0x3EF,10,36},
    {0x3F0,10,57},
    {0x3F1,10,37},
    {0x3F2,10,58},
    {0x3F3,10,44},
    {0x3F4,10,51},
    {0x3F5,10,23},
    {0x3F6,10,59},
    {0x3F7,10,52},
    {0x3F8,10,45},
    {0x3F9,10,38},
    {0x3FA,10,31},
    {0x7F6,11,56},
    {0x7F7,11,7},
    {0x7F8,11,53},
    {0x7F9,11,46},
    {0x7FA,11,60},
    {0x7FB,11,39},
    {0x7FC,11,47},
    {0x7FD,11,61},
    {0xFFC,12,62},
    {0xFFD,12,54},
    {0xFFE,12,55},
    {0xFFF,12,63}
}};

// ISO/IEC 13818-7:2004 Annex A, Table A.9 (unsigned pairs, LAV=7).
constexpr std::array<Entry,64> kCodebook8{{
    {0xe,5,0},
    {0x5,4,1},
    {0x10,5,2},
    {0x30,6,3},
    {0x6f,7,4},
    {0xf1,8,5},
    {0x1fa,9,6},
    {0x3fe,10,7},
    {0x3,4,8},
    {0x0,3,9},
    {0x4,4,10},
    {0x12,5,11},
    {0x2c,6,12},
    {0x6a,7,13},
    {0x75,7,14},
    {0xf8,8,15},
    {0xf,5,16},
    {0x2,4,17},
    {0x6,4,18},
    {0x14,5,19},
    {0x2e,6,20},
    {0x69,7,21},
    {0x72,7,22},
    {0xf5,8,23},
    {0x2f,6,24},
    {0x11,5,25},
    {0x13,5,26},
    {0x2a,6,27},
    {0x32,6,28},
    {0x6c,7,29},
    {0xec,8,30},
    {0xfa,8,31},
    {0x71,7,32},
    {0x2b,6,33},
    {0x2d,6,34},
    {0x31,6,35},
    {0x6d,7,36},
    {0x70,7,37},
    {0xf2,8,38},
    {0x1f9,9,39},
    {0xef,8,40},
    {0x68,7,41},
    {0x33,6,42},
    {0x6b,7,43},
    {0x6e,7,44},
    {0xee,8,45},
    {0xf9,8,46},
    {0x3fc,10,47},
    {0x1f8,9,48},
    {0x74,7,49},
    {0x73,7,50},
    {0xed,8,51},
    {0xf0,8,52},
    {0xf6,8,53},
    {0x1f6,9,54},
    {0x1fd,9,55},
    {0x3fd,10,56},
    {0xf3,8,57},
    {0xf4,8,58},
    {0xf7,8,59},
    {0x1f7,9,60},
    {0x1fb,9,61},
    {0x1fc,9,62},
    {0x3ff,10,63}
}};

template <std::size_t N>
constexpr bool valid_table(const std::array<Entry,N>& table) noexcept {
    for (std::size_t i=0;i<table.size();++i) {
        const auto& a=table[i];
        if (a.length == 0U || a.length > 16U ||
            a.code >= (1U << a.length)) return false;
        for (std::size_t k=0;k<i;++k) if (table[k].index==a.index) return false;
        for (std::size_t j=i+1;j<table.size();++j) {
            const auto& b=table[j];
            if (a.length <= b.length && (b.code >> (b.length-a.length)) == a.code) return false;
            if (b.length < a.length && (a.code >> (a.length-b.length)) == b.code) return false;
        }
    }
    return true;
}
static_assert(valid_table(kCodebook1), "AAC spectral codebook 1 must be prefix-free");
static_assert(valid_table(kCodebook2), "AAC spectral codebook 2 must be prefix-free");
static_assert(valid_table(kCodebook3), "AAC spectral codebook 3 must be prefix-free");
static_assert(valid_table(kCodebook4), "AAC spectral codebook 4 must be prefix-free");
static_assert(valid_table(kCodebook5), "AAC spectral codebook 5 must be prefix-free");
static_assert(valid_table(kCodebook6), "AAC spectral codebook 6 must be prefix-free");
static_assert(valid_table(kCodebook7), "AAC spectral codebook 7 must be prefix-free");
static_assert(valid_table(kCodebook8), "AAC spectral codebook 8 must be prefix-free");

template <std::size_t N>
AacSpectralHuffmanResult decode_quad(AacBitReader& bits, const std::array<Entry,N>& table, bool unsigned_values=false) noexcept {
    AacBitReader candidate = bits;
    std::uint32_t code=0U;
    std::uint8_t max_length=0U;
    for (const auto& entry:table) if (entry.length>max_length) max_length=entry.length;
    for (std::uint8_t length=1U; length<=max_length; ++length) {
        std::uint32_t bit{};
        if (!candidate.read_bits(1U, bit)) return {AacSpectralHuffmanStatus::truncated, {}};
        code=(code<<1U)|bit;
        for (const auto& entry:table) {
            if (entry.length != length || entry.code != code) continue;
            std::uint32_t index=entry.index;
            AacSpectralTuple tuple{};
            for (int component=3; component>=0; --component) {
                const auto digit=index%3U;
                tuple.values[static_cast<std::size_t>(component)] = static_cast<std::int16_t>(unsigned_values ? digit : static_cast<int>(digit)-1);
                index/=3U;
            }
            if (unsigned_values) {
                for (auto& value : tuple.values) {
                    if (value == 0) continue;
                    std::uint32_t sign{};
                    if (!candidate.read_bits(1U, sign)) return {AacSpectralHuffmanStatus::truncated, {}};
                    if (sign != 0U) value = static_cast<std::int16_t>(-value);
                }
            }
            bits = candidate;
            return {AacSpectralHuffmanStatus::success, tuple};
        }
    }
    return {AacSpectralHuffmanStatus::invalid_codeword, {}};
}

template <std::size_t N>
AacSpectralHuffmanResult decode_pair_signed(AacBitReader& bits, const std::array<Entry,N>& table) noexcept {
    AacBitReader candidate = bits;
    std::uint32_t code=0U;
    std::uint8_t max_length=0U;
    for (const auto& entry:table) if (entry.length>max_length) max_length=entry.length;
    for (std::uint8_t length=1U; length<=max_length; ++length) {
        std::uint32_t bit{};
        if (!candidate.read_bits(1U, bit)) return {AacSpectralHuffmanStatus::truncated, {}};
        code=(code<<1U)|bit;
        for (const auto& entry:table) {
            if (entry.length != length || entry.code != code) continue;
            const auto index=static_cast<int>(entry.index);
            AacSpectralTuple tuple{};
            tuple.values[0]=static_cast<std::int16_t>((index % 9)-4);
            tuple.values[1]=static_cast<std::int16_t>((index / 9)-4);
            bits=candidate;
            return {AacSpectralHuffmanStatus::success, tuple};
        }
    }
    return {AacSpectralHuffmanStatus::invalid_codeword, {}};
}

template <std::size_t N>
AacSpectralHuffmanResult decode_pair_unsigned(AacBitReader& bits, const std::array<Entry,N>& table, std::uint8_t lav) noexcept {
    AacBitReader candidate = bits;
    std::uint32_t code=0U;
    std::uint8_t max_length=0U;
    for (const auto& entry:table) if (entry.length>max_length) max_length=entry.length;
    for (std::uint8_t length=1U; length<=max_length; ++length) {
        std::uint32_t bit{};
        if (!candidate.read_bits(1U, bit)) return {AacSpectralHuffmanStatus::truncated, {}};
        code=(code<<1U)|bit;
        for (const auto& entry:table) {
            if (entry.length != length || entry.code != code) continue;
            const auto radix=static_cast<int>(lav)+1;
            const auto index=static_cast<int>(entry.index);
            AacSpectralTuple tuple{};
            tuple.values[0]=static_cast<std::int16_t>(index / radix);
            tuple.values[1]=static_cast<std::int16_t>(index % radix);
            for (std::size_t i=0;i<2U;++i) {
                if (tuple.values[i]==0) continue;
                std::uint32_t sign{};
                if (!candidate.read_bits(1U,sign)) return {AacSpectralHuffmanStatus::truncated,{}};
                if (sign!=0U) tuple.values[i]=static_cast<std::int16_t>(-tuple.values[i]);
            }
            bits=candidate;
            return {AacSpectralHuffmanStatus::success,tuple};
        }
    }
    return {AacSpectralHuffmanStatus::invalid_codeword,{}};
}

}
AacSpectralHuffmanResult decode_aac_spectral_huffman(AacBitReader& bits, std::uint8_t codebook) noexcept {
    if (codebook==1U) return decode_quad(bits,kCodebook1);
    if (codebook==2U) return decode_quad(bits,kCodebook2);
    if (codebook==3U) return decode_quad(bits,kCodebook3,true);
    if (codebook==4U) return decode_quad(bits,kCodebook4,true);
    if (codebook==5U) return decode_pair_signed(bits,kCodebook5);
    if (codebook==6U) return decode_pair_signed(bits,kCodebook6);
    if (codebook==7U) return decode_pair_unsigned(bits,kCodebook7,7U);
    if (codebook==8U) return decode_pair_unsigned(bits,kCodebook8,7U);
    return {AacSpectralHuffmanStatus::unsupported_codebook, {}};
}
}
