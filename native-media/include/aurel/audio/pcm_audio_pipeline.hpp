#pragma once
#include "aurel/audio/audio_output.hpp"
#include "aurel/container/media_info.hpp"
#include "aurel/container/media_packet.hpp"
#include "aurel/io/file_reader.hpp"
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace aurel::audio {
struct DecodedAudioChunk {
    AudioFormat format;
    std::uint64_t track_id{};
    std::int64_t timestamp_ns{};
    std::uint64_t duration_ns{};
    bool has_duration{};
    std::vector<float> samples;
};

// Reads and decodes only PCM S16LE audio packets. Supported identifiers:
// Matroska A_PCM/INT/LIT and MP4 sowt. Other codecs are rejected explicitly.
[[nodiscard]] std::optional<DecodedAudioChunk> decode_pcm_audio_packet(
    const aurel::io::FileReader& file,
    const aurel::container::TrackInfo& track,
    const aurel::container::MediaPacket& packet,
    std::string& error);

class PcmAudioRenderer {
public:
    explicit PcmAudioRenderer(std::unique_ptr<AudioOutput> output);
    ~PcmAudioRenderer();
    PcmAudioRenderer(const PcmAudioRenderer&) = delete;
    PcmAudioRenderer& operator=(const PcmAudioRenderer&) = delete;

    // Decodes one PCM packet and submits it to the native output. The first
    // packet starts the device; later packets must retain the same format.
    [[nodiscard]] bool submit(
        const aurel::io::FileReader& file,
        const aurel::container::TrackInfo& track,
        const aurel::container::MediaPacket& packet,
        std::string& error);
    void stop() noexcept;
    [[nodiscard]] bool is_running() const noexcept;

private:
    std::unique_ptr<AudioOutput> output_;
    std::optional<AudioFormat> format_;
};
}
