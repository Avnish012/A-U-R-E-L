#pragma once
#include <cstdint>
#include <memory>
#include <span>
#include <string>

namespace aurel::audio {
struct AudioFormat {
    std::uint32_t sample_rate{};
    std::uint32_t channels{};
    [[nodiscard]] bool valid() const noexcept {
        return sample_rate >= 8000U && sample_rate <= 384000U &&
               channels >= 1U && channels <= 8U;
    }
};

class AudioOutput {
public:
    virtual ~AudioOutput() = default;
    virtual bool start(AudioFormat format, std::string& error) = 0;
    virtual bool write(std::span<const float> samples, std::string& error) = 0;
    // Returns frames played by the device since start(), not frames merely submitted.
    // Unsupported backends return false without fabricating a clock position.
    [[nodiscard]] virtual bool get_played_frames(std::uint64_t& frames,
                                                  std::string& error) {
        frames = 0;
        error = "Hardware playback clock is unavailable on this audio backend.";
        return false;
    }
    virtual void stop() noexcept = 0;
    [[nodiscard]] virtual bool is_running() const noexcept = 0;
};

[[nodiscard]] std::unique_ptr<AudioOutput> create_default_audio_output();
}
