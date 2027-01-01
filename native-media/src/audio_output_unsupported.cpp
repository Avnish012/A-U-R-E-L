#include "aurel/audio/audio_output.hpp"

namespace aurel::audio {
namespace {
class UnsupportedAudioOutput final : public AudioOutput {
public:
    bool start(AudioFormat format, std::string& error) override {
        if (!format.valid()) {
            error = "Invalid audio format.";
        } else {
            error = "Native audio output is not implemented for this platform yet.";
        }
        return false;
    }
    bool write(std::span<const float>, std::string& error) override {
        error = "Audio output is not running.";
        return false;
    }
    void stop() noexcept override {}
    [[nodiscard]] bool is_running() const noexcept override { return false; }
};
}
std::unique_ptr<AudioOutput> create_default_audio_output() {
    return std::make_unique<UnsupportedAudioOutput>();
}
}
