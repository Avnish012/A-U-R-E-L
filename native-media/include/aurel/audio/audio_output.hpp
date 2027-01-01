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
    // Starts the operating-system output device for interleaved float32 samples.
    virtual bool start(AudioFormat format, std::string& error) = 0;
    // Blocks as needed until all complete interleaved frames are submitted.
    virtual bool write(std::span<const float> samples, std::string& error) = 0;
    virtual void stop() noexcept = 0;
    [[nodiscard]] virtual bool is_running() const noexcept = 0;
};

// Returns the native output backend for this platform. Unsupported platforms
// return a backend whose start() reports a clear error.
[[nodiscard]] std::unique_ptr<AudioOutput> create_default_audio_output();
}
