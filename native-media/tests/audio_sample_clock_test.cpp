#include "aurel/audio/audio_sample_clock.hpp"
#include <cstdint>
#include <iostream>
#include <limits>

int main() {
    aurel::audio::AudioSampleClock clock;
    if (clock.is_started() || clock.position_ns()) return 1;
    if (!clock.start(5000000000LL, 48000U)) return 1;
    if (clock.position_ns() != 5000000000LL) return 1;
    if (!clock.advance(24000U) || clock.position_ns() != 5500000000LL) return 1;
    if (!clock.advance(24000U) || clock.position_ns() != 6000000000LL) return 1;
    if (clock.advance(std::numeric_limits<std::uint64_t>::max())) return 1;
    if (clock.position_ns() != 6000000000LL) return 1;
    if (clock.start(0, 7999U) || clock.position_ns() != 6000000000LL) return 1;
    if (!clock.start(-1000000000LL, 44100U) || !clock.advance(44100U) ||
        clock.position_ns() != 0LL) return 1;
    clock.reset();
    if (clock.is_started() || clock.position_ns()) return 1;
    std::cout << "Audio sample clock tests passed\n";
    return 0;
}
