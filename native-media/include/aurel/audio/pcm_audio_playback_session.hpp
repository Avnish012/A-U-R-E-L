#pragma once
#include "aurel/audio/pcm_audio_pipeline.hpp"
#include "aurel/container/media_packet_queue.hpp"
#include "aurel/io/file_reader.hpp"
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

namespace aurel::audio {
// Dedicated consumer for a demuxer's bounded packet queue. The referenced
// file, track, and queue must outlive this session. stop() closes the queue.
class PcmAudioPlaybackSession {
public:
    PcmAudioPlaybackSession(aurel::io::FileReader& file,
                            const aurel::container::TrackInfo& track,
                            aurel::container::MediaPacketQueue& queue,
                            std::unique_ptr<PcmAudioRenderer> renderer);
    ~PcmAudioPlaybackSession();
    PcmAudioPlaybackSession(const PcmAudioPlaybackSession&) = delete;
    PcmAudioPlaybackSession& operator=(const PcmAudioPlaybackSession&) = delete;

    [[nodiscard]] bool start(std::string& error);
    void stop() noexcept;
    [[nodiscard]] bool is_running() const noexcept;
    [[nodiscard]] std::string last_error() const;

private:
    void consume() noexcept;

    aurel::io::FileReader& file_;
    const aurel::container::TrackInfo& track_;
    aurel::container::MediaPacketQueue& queue_;
    std::unique_ptr<PcmAudioRenderer> renderer_;
    std::thread worker_;
    std::atomic<bool> running_{false};
    std::atomic<bool> started_{false};
    mutable std::mutex error_mutex_;
    std::string error_;
};
}
