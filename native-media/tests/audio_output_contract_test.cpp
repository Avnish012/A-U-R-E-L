#include "aurel/audio/audio_output.hpp"
#include <cstdint>
#include <iostream>
#include <string>

int main() {
    using aurel::audio::AudioFormat;
    if (!AudioFormat{48000U, 2U}.valid() ||
        !AudioFormat{8000U, 1U}.valid() ||
        !AudioFormat{384000U, 8U}.valid()) return 1;
    if (AudioFormat{0U, 2U}.valid() || AudioFormat{48000U, 0U}.valid() ||
        AudioFormat{48000U, 9U}.valid() || AudioFormat{500000U, 2U}.valid()) return 1;

    auto output = aurel::audio::create_default_audio_output();
    std::string error;
    if (!output || output->start(AudioFormat{0U, 2U}, error) || error.empty()) return 1;

    std::uint64_t played_frames = 123U;
    error.clear();
    if (output->get_played_frames(played_frames, error) || played_frames != 0U || error.empty()) {
        std::cerr << "Hardware clock must not report a fabricated position when stopped\n";
        return 1;
    }
    std::cout << "Audio output contract tests passed\n";
    return 0;
}
