#include "aurel/audio/pcm_audio_pipeline.hpp"
#include "aurel/codec/pcm_s16le_decoder.hpp"
#include "aurel/codec/pcm_integer_decoder.hpp"
#include "aurel/codec/pcm_float_decoder.hpp"
#include "aurel/codec/flac_stream_info.hpp"
#include "aurel/codec/flac_frame_decoder.hpp"
#include <cmath>
#include <limits>

namespace aurel::audio {
namespace {
constexpr std::uint64_t kMaxPcmPacketBytes = 64ULL * 1024ULL * 1024ULL;

struct PcmCodecFormat {
    std::uint32_t bits_per_sample{};
    bool big_endian{};
    bool floating_point{};
};
std::optional<PcmCodecFormat> pcm_codec_format(const std::string& codec,
                                                std::uint32_t declared_bits) {
    if (codec == "A_PCM/INT/LIT")
        return PcmCodecFormat{declared_bits == 0U ? 16U : declared_bits, false};
    if (codec == "A_PCM/INT/BIG")
        return PcmCodecFormat{declared_bits == 0U ? 16U : declared_bits, true};
    if (codec == "sowt") return PcmCodecFormat{16U, false};
    if (codec == "twos") return PcmCodecFormat{16U, true};
    if (codec == "in24") return PcmCodecFormat{24U, true};
    if (codec == "in32") return PcmCodecFormat{32U, true, false};
    if (codec == "A_PCM/FLOAT/IEEE")
        return PcmCodecFormat{declared_bits == 0U ? 32U : declared_bits, false, true};
    if (codec == "fl32") return PcmCodecFormat{32U, true, true};
    if (codec == "fl64") return PcmCodecFormat{64U, true, true};
    return std::nullopt;
}
bool supported_flac_codec(const std::string& codec) {
    return codec == "A_FLAC" || codec == "fLaC";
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

std::optional<DecodedAudioChunk> decode_flac_audio_packet(
    const aurel::io::FileReader& file,
    const aurel::container::TrackInfo& track,
    const aurel::container::MediaPacket& packet,
    std::string& error) {
    const auto stream = aurel::codec::parse_flac_stream_info(track.codec_private_data);
    if (!stream) {
        error = "FLAC track is missing valid STREAMINFO codec initialization data.";
        return std::nullopt;
    }
    if (track.channels != 0U && track.channels != stream->channels) {
        error = "FLAC channel count does not match the container track.";
        return std::nullopt;
    }
    if (!std::isfinite(track.sample_rate) || track.sample_rate < 0.0 ||
        track.sample_rate > 384000.0 ||
        (track.sample_rate > 0.0 && std::floor(track.sample_rate) != track.sample_rate)) {
        error = "FLAC track sample rate is not an integer.";
        return std::nullopt;
    }
    if (track.sample_rate > 0.0 &&
        static_cast<std::uint32_t>(track.sample_rate) != stream->sample_rate) {
        error = "FLAC sample rate does not match STREAMINFO.";
        return std::nullopt;
    }

    std::vector<std::uint8_t> bytes;
    if (!packet.frames.empty()) {
        for (const auto& frame : packet.frames) {
            if (!append_range(file, frame, bytes)) {
                error = "Unable to read Matroska FLAC frame or packet exceeds the 64 MiB safety limit.";
                return std::nullopt;
            }
        }
    } else {
        if (packet.size == 0U || packet.size > kMaxPcmPacketBytes ||
            packet.size > std::numeric_limits<std::size_t>::max()) {
            error = "MP4 FLAC sample has an invalid size.";
            return std::nullopt;
        }
        bytes.resize(static_cast<std::size_t>(packet.size));
        if (!file.read_at(packet.file_offset, bytes)) {
            error = "Unable to read MP4 FLAC sample from the media file.";
            return std::nullopt;
        }
    }
    if (bytes.empty()) {
        error = "FLAC packet is empty.";
        return std::nullopt;
    }

    DecodedAudioChunk chunk;
    chunk.format = {stream->sample_rate, stream->channels};
    chunk.track_id = packet.track_id;
    chunk.timestamp_ns = packet.timestamp_ns;
    chunk.duration_ns = packet.duration_ns;
    chunk.has_duration = packet.has_duration;

    std::size_t offset = 0;
    constexpr std::size_t kMaxDecodedSamples = 32U * 1024U * 1024U;
    while (offset < bytes.size()) {
        const auto decoded = aurel::codec::decode_flac_frame(
            std::span<const std::uint8_t>(bytes).subspan(offset),
            stream->sample_rate, stream->channels, stream->bits_per_sample);
        if (!decoded || decoded->bytes_consumed == 0U ||
            decoded->bytes_consumed > bytes.size() - offset) {
            error = "FLAC frame is invalid, incomplete, or failed CRC validation.";
            return std::nullopt;
        }
        if (decoded->interleaved_samples.size() >
            kMaxDecodedSamples - chunk.samples.size()) {
            error = "Decoded FLAC packet exceeds the 32-million-sample safety limit.";
            return std::nullopt;
        }
        const double scale = std::ldexp(1.0, static_cast<int>(stream->bits_per_sample) - 1);
        for (const auto sample : decoded->interleaved_samples) {
            chunk.samples.push_back(static_cast<float>(static_cast<double>(sample) / scale));
        }
        offset += decoded->bytes_consumed;
    }
    if (chunk.samples.empty() ||
        chunk.samples.size() % stream->channels != 0U) {
        error = "FLAC packet did not produce complete PCM audio frames.";
        return std::nullopt;
    }
    error.clear();
    return chunk;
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
    if (supported_flac_codec(track.codec) && packet.codec == track.codec) {
        return decode_flac_audio_packet(file, track, packet, error);
    }
    const auto pcm_format = pcm_codec_format(track.codec, track.bits_per_sample);
    if (!pcm_format || packet.codec != track.codec) {
        error = "Unsupported audio codec: this pipeline currently decodes FLAC and integer/floating-point PCM.";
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

    auto decoded = pcm_format->floating_point
        ? aurel::codec::decode_pcm_float(
            bytes, track.channels, pcm_format->bits_per_sample, pcm_format->big_endian)
        : aurel::codec::decode_pcm_integer(
            bytes, track.channels, pcm_format->bits_per_sample, pcm_format->big_endian);
    if (!decoded) {
        error = "PCM packet has an unsupported sample format, invalid floating-point value, or is not aligned to complete audio frames.";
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
