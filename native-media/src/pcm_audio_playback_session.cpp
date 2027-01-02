#include "aurel/audio/pcm_audio_playback_session.hpp"
#include <exception>
#include <utility>

namespace aurel::audio {
PcmAudioPlaybackSession::PcmAudioPlaybackSession(
    aurel::io::FileReader& file,
    const aurel::container::TrackInfo& track,
    aurel::container::MediaPacketQueue& queue,
    std::unique_ptr<PcmAudioRenderer> renderer)
    : file_(file), track_(track), queue_(queue), renderer_(std::move(renderer)) {}

PcmAudioPlaybackSession::~PcmAudioPlaybackSession() { stop(); }

bool PcmAudioPlaybackSession::start(std::string& error) {
    if (!renderer_) {
        error = "No PCM renderer was provided.";
        return false;
    }
    bool expected = false;
    if (!started_.compare_exchange_strong(expected, true)) {
        error = "PCM playback session can only be started once.";
        return false;
    }
    {
        std::lock_guard lock(error_mutex_);
        error_.clear();
    }
    running_.store(true);
    try {
        worker_ = std::thread(&PcmAudioPlaybackSession::consume, this);
    } catch (const std::exception& exception) {
        running_.store(false);
        error = std::string("Unable to start PCM audio consumer: ") + exception.what();
        std::lock_guard lock(error_mutex_);
        error_ = error;
        return false;
    }
    error.clear();
    return true;
}

void PcmAudioPlaybackSession::stop() noexcept {
    queue_.close();
    if (worker_.joinable()) worker_.join();
    running_.store(false);
    if (renderer_) renderer_->stop();
}

bool PcmAudioPlaybackSession::is_running() const noexcept {
    return running_.load();
}

std::string PcmAudioPlaybackSession::last_error() const {
    std::lock_guard lock(error_mutex_);
    return error_;
}

void PcmAudioPlaybackSession::consume() noexcept {
    while (true) {
        auto packet = queue_.pop();
        if (!packet) break;
        if (packet->kind != aurel::container::TrackKind::audio ||
            packet->track_id != track_.number) continue;

        std::string error;
        if (!renderer_->submit(file_, track_, *packet, error)) {
            {
                std::lock_guard lock(error_mutex_);
                error_ = error.empty() ? "PCM audio packet processing failed." : error;
            }
            // Wake a demuxer blocked by queue back-pressure.
            queue_.close();
            break;
        }
    }
    renderer_->stop();
    running_.store(false);
}
}
