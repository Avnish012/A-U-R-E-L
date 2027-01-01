#include "aurel/audio/audio_output.hpp"
#include <iostream>
#include <string>

int main() {
    using aurel::audio::AudioFormat;
    if (!AudioFormat{48000U, 2U}.valid() ||
        !AudioFormat{8000U, 1U}.valid() ||
        !AudioFormat{384000U, 8U}.valid()) {
        std::cerr << "Valid audio format rejected\n";
        return 1;
    }
    if (AudioFormat{0U, 2U}.valid() ||
        AudioFormat{48000U, 0U}.valid() ||
        AudioFormat{48000U, 9U}.valid() ||
        AudioFormat{500000U, 2U}.valid()) {
        std::cerr << "Invalid audio format accepted\n";
        return 1;
    }
    auto output = aurel::audio::create_default_audio_output();
    std::string error;
    if (!output || output->start(AudioFormat{0U, 2U}, error) || error.empty()) {
        std::cerr << "Audio backend did not reject an invalid format\n";
        return 1;
    }
    std::cout << "Audio output contract tests passed\n";
    return 0;
}
