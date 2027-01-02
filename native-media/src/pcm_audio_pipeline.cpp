#include "aurel/audio/pcm_audio_pipeline.hpp"
#include "aurel/codec/pcm_s16le_decoder.hpp"
#include <cmath>
#include <limits>

namespace aurel::audio {
namespace {
constexpr std::uint64_t kMaxPcmPacketBytes = 64ULL * 1024ULL * 1024ULL;

bool supported_pcm_codec(const std::string& codec) {
    return codec == "A_PCM/INT/LIT" || codec == "sowt";
}

bool append_range(const aurel::io::FileReader& file,
                  const aurel::container::MatroskaFrameRange& range,
                  std::vector<std::uint8_t>& bytes) {
    if (range.size > kMaxPcmPacketBytes ||
        bytes.size() > kMaxPcmPacketBytes - range.size ||
        range.size > std::numeric_limits<std::size_t>::max()) {
        return false;
    }
    const auto old_size = bytes.size();
    bytes.resize(old_size + static_cast<std::size_t>(range.size));
    if (!file.read_at(range.offset,
                      std::span<std::uint8_t>(bytes).subspan(old_size))) {
        bytes.resize(old_size);
        return false;
    }
    return true;
}
}

std::optional<DecodedAudioChunk> decode_pcm_audio_packet(
    const aurel::io::FileReader& file,
    const aurel::container::TrackInfo& track,
    const aurel::container::MediaPacket& packet,
    std::string& error) {
    if (track.kind != aurel::container::TrackKind::audio ||
        packet.kind != aurel::container::TrackKind::audio ||
        track.number != packet.track_id) {
        error = "Packet and audio track do not match.";
        return std::nullopt;
    }
    if (!supported_pcm_codec(track.codec) || packet.codec != track.codec) {
        error = "Unsupported audio codec: this pipeline currently decodes PCM S16LE only.";
        return std::nullopt;
    }
    if (track.channels == 0U || track.channels > 8U ||
        !std::isfinite(track.sample_rate) || track.sample_rate < 8000.0 ||
        track.sample_rate > 384000.0 ||
        std::floor(track.sample_rate) != track.sample_rate) {
        error = "Audio track has an invalid channel count or sample rate.";
        return std::nullopt;
    }

    std::vector<std::uint8_t> bytes;
    if (!packet.frames.empty()) {
        for (const auto& frame : packet.frames) {
            if (!append_range(file, frame, bytes)) {
                error = "Unable to read Matroska PCM frame or packet exceeds the 64 MiB safety limit.";
                return std::nullopt;
            }
        }
    } else {
        if (packet.size == 0U || packet.size > kMaxPcmPacketBytes ||
            packet.size > std::numeric_limits<std::size_t>::max()) {
            error = "MP4 PCM sample has an invalid size.";
            return std::nullopt;
        }
        bytes.resize(static_cast<std::size_t>(packet.size));
        if (!file.read_at(packet.file_offset, bytes)) {
            error = "Unable to read MP4 PCM sample from the media file.";
            return std::nullopt;
        }
    }

    auto decoded = aurel::codec::decode_pcm_s16le(bytes, track.channels);
    if (!decoded) {
        error = "PCM S16LE packet is not aligned to complete audio frames.";
        return std::nullopt;
    }

    DecodedAudioChunk chunk;
    chunk.format = {static_cast<std::uint32_t>(track.sample_rate), track.channels};
    chunk.track_id = packet.track_id;
    chunk.timestamp_ns = packet.timestamp_ns;
    chunk.duration_ns = packet.duration_ns;
    chunk.has_duration = packet.has_duration;
    chunk.samples = std::move(*decoded);
    error.clear();
    return chunk;
}

PcmAudioRenderer::PcmAudioRenderer(std::unique_ptr<AudioOutput> output)
    : output_(std::move(output)) {}

PcmAudioRenderer::~PcmAudioRenderer() { stop(); }

bool PcmAudioRenderer::submit(
    const aurel::io::FileReader& file,
    const aurel::container::TrackInfo& track,
    const aurel::container::MediaPacket& packet,
    std::string& error) {
    if (!output_) {
        error = "No native audio output backend is available.";
        return false;
    }
    auto chunk = decode_pcm_audio_packet(file, track, packet, error);
    if (!chunk) return false;

    if (!format_) {
        if (!output_->start(chunk->format, error)) return false;
        if (!sample_clock_.start(chunk->timestamp_ns, chunk->format.sample_rate)) {
            output_->stop();
            error = "Unable to initialize the audio media timeline.";
            return false;
        }
        last_played_frames_ = 0;
        format_ = chunk->format;
    } else if (format_->sample_rate != chunk->format.sample_rate ||
               format_->channels != chunk->format.channels) {
        error = "Audio format changed; stop and recreate the renderer before switching tracks.";
        return false;
    }

    if (!output_->write(chunk->samples, error)) {
        stop();
        return false;
    }
    error.clear();
    return true;
}

void PcmAudioRenderer::stop() noexcept {
    if (output_) output_->stop();
    format_.reset();
    sample_clock_.reset();
    last_played_frames_ = 0;
}

bool PcmAudioRenderer::is_running() const noexcept {
    return output_ && output_->is_running();
}

bool PcmAudioRenderer::get_playback_position_ns(std::int64_t& position_ns,
                                                std::string& error) {
    if (!output_ || !format_ || !sample_clock_.is_started() || !output_->is_running()) {
        error = "PCM audio renderer is not running.";
        return false;
    }
    std::uint64_t played_frames = 0;
    if (!output_->get_played_frames(played_frames, error)) return false;
    if (played_frames < last_played_frames_) {
        error = "Audio device playback position moved backwards.";
        return false;
    }
    if (!sample_clock_.advance(played_frames - last_played_frames_)) {
        error = "Audio media timeline overflow.";
        return false;
    }
    last_played_frames_ = played_frames;
    const auto position = sample_clock_.position_ns();
    if (!position) {
        error = "Audio media timeline position is unavailable.";
        return false;
    }
    position_ns = *position;
    error.clear();
    return true;
}
}
