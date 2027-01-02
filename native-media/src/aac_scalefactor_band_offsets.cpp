#include "aurel/codec/aac_scalefactor_band_offsets.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace aurel::codec {
namespace {

// Boundaries are expressed in spectral lines. The final entry is the window
// length (1024 or 128), so the array size is number_of_bands + 1.
constexpr std::uint16_t long_96[] = {
    0,4,8,12,16,20,24,28,32,36,40,44,48,52,56,64,72,80,88,96,
    108,120,132,144,156,172,188,212,240,276,320,384,448,512,576,
    640,704,768,832,896,960,1024
};
constexpr std::uint16_t long_64[] = {
    0,4,8,12,16,20,24,28,32,36,40,44,48,52,56,64,72,80,88,100,
    112,124,140,156,172,192,216,240,268,304,344,384,424,464,504,
    544,584,624,664,704,744,784,824,864,904,944,984,1024
};
constexpr std::uint16_t long_48[] = {
    0,4,8,12,16,20,24,28,32,36,40,48,56,64,72,80,88,96,108,120,
    132,144,160,176,196,216,240,264,292,320,352,384,416,448,480,
    512,544,576,608,640,672,704,736,768,800,832,864,896,928,1024
};
constexpr std::uint16_t long_32[] = {
    0,4,8,12,16,20,24,28,32,36,40,48,56,64,72,80,88,96,108,120,
    132,144,160,176,196,216,240,264,292,320,352,384,416,448,480,
    512,544,576,608,640,672,704,736,768,800,832,864,896,928,960,
    992,1024
};
constexpr std::uint16_t long_24[] = {
    0,4,8,12,16,20,24,28,32,36,40,44,52,60,68,76,84,92,100,108,
    116,124,136,148,160,172,188,204,220,240,260,284,308,336,364,
    396,432,468,508,552,600,652,704,768,832,896,960,1024
};
constexpr std::uint16_t long_16[] = {
    0,8,16,24,32,40,48,56,64,72,80,88,100,112,124,136,148,160,
    172,184,196,212,228,244,260,280,300,320,344,368,396,424,456,
    492,532,572,616,664,716,772,832,896,960,1024
};
constexpr std::uint16_t long_8[] = {
    0,12,24,36,48,60,72,84,96,108,120,132,144,156,172,188,204,
    220,236,252,268,288,308,328,348,372,396,420,448,476,508,544,
    580,620,664,712,764,820,880,944,1024
};

constexpr std::uint16_t short_96[] = {
    0,4,8,12,16,20,24,32,40,48,64,92,128
};
constexpr std::uint16_t short_48[] = {
    0,4,8,12,16,20,28,36,44,56,68,80,96,112,128
};
constexpr std::uint16_t short_24[] = {
    0,4,8,12,16,20,24,28,36,44,52,64,76,92,108,128
};
constexpr std::uint16_t short_16[] = {
    0,4,8,12,16,20,24,28,32,40,48,60,72,88,108,128
};
constexpr std::uint16_t short_8[] = {
    0,4,8,12,16,20,24,28,36,44,52,60,72,88,108,128
};

template <std::size_t N>
constexpr std::span<const std::uint16_t> view(const std::uint16_t (&values)[N]) {
    return {values, N};
}

} // namespace

std::span<const std::uint16_t>
aac_lc_scalefactor_band_offsets(std::uint8_t index, bool short_window) noexcept {
    if (index > 12U) return {};

    if (short_window) {
        switch (index) {
        case 0U: case 1U: case 2U: return view(short_96);
        case 3U: case 4U: case 5U: return view(short_48);
        case 6U: case 7U: return view(short_24);
        case 8U: case 9U: case 10U: return view(short_16);
        case 11U: case 12U: return view(short_8);
        default: return {};
        }
    }

    switch (index) {
    case 0U: case 1U: return view(long_96);
    case 2U: return view(long_64);
    case 3U: case 4U: return view(long_48);
    case 5U: return view(long_32);
    case 6U: case 7U: return view(long_24);
    case 8U: case 9U: case 10U: return view(long_16);
    case 11U: case 12U: return view(long_8);
    default: return {};
    }
}

}
