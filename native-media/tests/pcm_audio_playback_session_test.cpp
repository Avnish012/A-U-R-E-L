#include "aurel/audio/pcm_audio_playback_session.hpp"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace {
class FakeOutput final : public aurel::audio::AudioOutput {
public:
    bool start(aurel::audio::AudioFormat value, std::string& error) override {
        if (!value.valid()) { error = "invalid format"; return false; }
        format = value; running = true; ++starts; error.clear(); return true;
    }
    bool write(std::span<const float> input, std::string& error) override {
        if (!running) { error = "output stopped"; return false; }
        samples.insert(samples.end(), input.begin(), input.end());
        error.clear(); return true;
    }
    bool get_played_frames(std::uint64_t& frames, std::string& error) override {
        if (!running) { frames = 0; error = "output stopped"; return false; }
        frames = 0; error.clear(); return true;
    }
    void stop() noexcept override { running = false; }
    bool is_running() const noexcept override { return running; }

    aurel::audio::AudioFormat format{};
    std::vector<float> samples;
    int starts{};
    bool running{};
};
}

int main() {
    const std::string path = "aurel_pcm_audio_session_test.bin";
    {
        std::ofstream output(path, std::ios::binary);
        const char pcm[] = {0, 0, 0, 0, static_cast<char>(0xff), 0x7f, 0, 0x40};
        output.write(pcm, sizeof(pcm));
    }

    int result = 0;
    try {
        aurel::io::FileReader file(path);
        aurel::container::TrackInfo track;
        track.number = 7;
        track.kind = aurel::container::TrackKind::audio;
        track.codec = "A_PCM/INT/LIT";
        track.channels = 2;
        track.sample_rate = 48000.0;

        aurel::container::MediaPacket ignored_video;
        ignored_video.track_id = 7;
        ignored_video.kind = aurel::container::TrackKind::video;
        aurel::container::MediaPacket ignored_other_track;
        ignored_other_track.track_id = 8;
        ignored_other_track.kind = aurel::container::TrackKind::audio;

        aurel::container::MediaPacket audio;
        audio.track_id = 7;
        audio.kind = aurel::container::TrackKind::audio;
        audio.codec = track.codec;
        audio.timestamp_ns = 1000;
        audio.frames.push_back({0, 8});

        aurel::container::MediaPacketQueue queue(8, 1024);
        if (!queue.push(std::move(ignored_video)) ||
            !queue.push(std::move(ignored_other_track)) ||
            !queue.push(std::move(audio))) {
            std::cerr << "Unable to queue test packets.\n";
            result = 1;
        }
        queue.close();

        auto fake = std::make_unique<FakeOutput>();
        auto* observed = fake.get();
        auto renderer = std::make_unique<aurel::audio::PcmAudioRenderer>(std::move(fake));
        aurel::audio::PcmAudioPlaybackSession session(file, track, queue, std::move(renderer));
        std::string error;
        if (!session.start(error)) {
            std::cerr << "Unable to start PCM session: " << error << "\n";
            result = 1;
        }
        session.stop();
        if (session.is_running() || !session.last_error().empty() ||
            observed->starts != 1 || observed->samples.size() != 4 ||
            observed->running) {
            std::cerr << "PCM session did not filter, consume, and stop correctly. "
                      << session.last_error() << "\n";
            result = 1;
        }
        if (session.start(error)) {
            std::cerr << "PCM session unexpectedly allowed a second start.\n";
            result = 1;
        }
    } catch (const std::exception& exception) {
        std::cerr << exception.what() << "\n";
        result = 1;
    }
    std::remove(path.c_str());
    if (result == 0) std::cout << "PCM audio playback session tests passed\n";
    return result;
}
