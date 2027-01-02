#include "aurel/audio/pcm_audio_pipeline.hpp"
#include "aurel/codec/flac_stream_info.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace {
class FakeOutput final : public aurel::audio::AudioOutput {
public:
    bool start(aurel::audio::AudioFormat f, std::string& error) override {
        if (!f.valid()) { error = "invalid"; return false; }
        format = f; running = true; ++starts; error.clear(); return true;
    }
    bool write(std::span<const float> values, std::string& error) override {
        if (!running) { error = "stopped"; return false; }
        samples.insert(samples.end(), values.begin(), values.end());
        error.clear(); return true;
    }
    bool get_played_frames(std::uint64_t& frames, std::string& error) override {
        if (!running) { frames = 0; error = "stopped"; return false; }
        frames = played_frames; error.clear(); return true;
    }
    void stop() noexcept override { running = false; }
    bool is_running() const noexcept override { return running; }
    aurel::audio::AudioFormat format{};
    std::vector<float> samples;
    int starts{};
    std::uint64_t played_frames{};
    bool running{};
};
}

int main() {
    const std::string path = "aurel_pcm_pipeline_test.bin";
    const std::string flac_path = "aurel_flac_pipeline_test.bin";
    {
        std::ofstream file(path, std::ios::binary);
        const char data[] = {0, 0, 0, static_cast<char>(0x80),
                             static_cast<char>(0xff), 0x7f, 0, 0x40};
        file.write(data, sizeof(data));
    }

    int result = 0;
    try {
        aurel::io::FileReader file(path);
        aurel::container::TrackInfo track;
        track.number = 2;
        track.kind = aurel::container::TrackKind::audio;
        track.codec = "A_PCM/INT/LIT";
        track.channels = 2;
        track.sample_rate = 48000.0;

        aurel::container::MediaPacket packet;
        packet.track_id = 2;
        packet.kind = aurel::container::TrackKind::audio;
        packet.codec = track.codec;
        packet.timestamp_ns = 123456;
        packet.frames.push_back({0, 8});

        std::string error;
        auto chunk = aurel::audio::decode_pcm_audio_packet(file, track, packet, error);
        if (!chunk || chunk->samples.size() != 4 ||
            chunk->format.sample_rate != 48000 || chunk->track_id != 2 ||
            chunk->timestamp_ns != 123456 || !error.empty()) {
            std::cerr << "Matroska PCM packet decode failed: " << error << "\n";
            result = 1;
        }

        auto fake = std::make_unique<FakeOutput>();
        auto* observed = fake.get();
        aurel::audio::PcmAudioRenderer renderer(std::move(fake));
        if (!renderer.submit(file, track, packet, error) ||
            !renderer.is_running() || observed->starts != 1 ||
            observed->samples.size() != 4) {
            std::cerr << "PCM renderer submit failed: " << error << "\n";
            result = 1;
        }
        if (!renderer.submit(file, track, packet, error) || observed->starts != 1) {
            std::cerr << "PCM renderer did not reuse the started output.\n";
            result = 1;
        }
        observed->played_frames = 4;
        std::int64_t playback_position = 0;
        if (!renderer.get_playback_position_ns(playback_position, error) ||
            playback_position != 206789) {
            std::cerr << "PCM renderer hardware clock integration failed: " << error << "\n";
            result = 1;
        }
        observed->played_frames = 2;
        if (renderer.get_playback_position_ns(playback_position, error)) {
            std::cerr << "PCM renderer accepted a backwards hardware clock.\n";
            result = 1;
        }
        renderer.stop();
        if (renderer.is_running()) {
            std::cerr << "PCM renderer did not stop.\n";
            result = 1;
        }

        // MP4 stores each PCM sample at one contiguous file offset.
        track.codec = "sowt";
        packet.codec = track.codec;
        packet.frames.clear();
        packet.file_offset = 0;
        packet.size = 8;
        auto mp4_chunk = aurel::audio::decode_pcm_audio_packet(file, track, packet, error);
        if (!mp4_chunk || mp4_chunk->samples.size() != 4) {
            std::cerr << "MP4 PCM sample decode failed: " << error << "\n";
            result = 1;
        }

        // Start a fresh stream, then verify that changing its format is rejected.
        track.sample_rate = 48000.0;
        if (!renderer.submit(file, track, packet, error)) {
            std::cerr << "PCM renderer could not start the MP4 stream: " << error << "\n";
            result = 1;
        }
        track.sample_rate = 44100.0;
        if (renderer.submit(file, track, packet, error)) {
            std::cerr << "Renderer accepted a mid-stream format change.\n";
            result = 1;
        }
        renderer.stop();
        track.sample_rate = 48000.0;

        // Matroska FLAC: STREAMINFO is codec private data; packets contain frames.
        track.channels = 1;
        track.sample_rate = 44100.0;
        track.codec = "A_FLAC";
        track.codec_private_data.assign(34U, 0U);
        track.codec_private_data[0] = 0U;
        track.codec_private_data[1] = 16U;
        track.codec_private_data[2] = 0U;
        track.codec_private_data[3] = 16U;
        const std::uint64_t packed =
            (std::uint64_t{44100U} << 44U) |
            (std::uint64_t{7U} << 36U) | 2U;
        for (unsigned i = 0; i < 8U; ++i)
            track.codec_private_data[10U + i] =
                static_cast<std::uint8_t>(packed >> (56U - i * 8U));

        std::vector<std::uint8_t> flac_frame{
            0xFFU, 0xF8U, 0x60U, 0x00U, 0x00U, 0x0FU, 0x00U,
            0x00U, 0x05U
        };
        std::uint8_t header_crc = 0U;
        for (std::size_t i = 0; i < 6U; ++i) {
            header_crc ^= flac_frame[i];
            for (unsigned bit = 0; bit < 8U; ++bit)
                header_crc = (header_crc & 0x80U) != 0U
                    ? static_cast<std::uint8_t>((header_crc << 1U) ^ 0x07U)
                    : static_cast<std::uint8_t>(header_crc << 1U);
        }
        flac_frame[6] = header_crc;
        std::uint16_t frame_crc = 0U;
        for (const auto byte : flac_frame) {
            frame_crc ^= static_cast<std::uint16_t>(std::uint16_t(byte) << 8U);
            for (unsigned bit = 0; bit < 8U; ++bit)
                frame_crc = (frame_crc & 0x8000U) != 0U
                    ? static_cast<std::uint16_t>((frame_crc << 1U) ^ 0x8005U)
                    : static_cast<std::uint16_t>(frame_crc << 1U);
        }
        flac_frame.push_back(static_cast<std::uint8_t>(frame_crc >> 8U));
        flac_frame.push_back(static_cast<std::uint8_t>(frame_crc));

        {
            std::ofstream flac_file(flac_path, std::ios::binary | std::ios::trunc);
            flac_file.write(reinterpret_cast<const char*>(flac_frame.data()),
                            static_cast<std::streamsize>(flac_frame.size()));
        }
        aurel::io::FileReader flac_reader(flac_path);
        packet.codec = track.codec;
        packet.frames.clear();
        packet.frames.push_back({0U, static_cast<std::uint64_t>(flac_frame.size())});
        auto flac_chunk = aurel::audio::decode_pcm_audio_packet(
            flac_reader, track, packet, error);
        if (!flac_chunk || flac_chunk->format.sample_rate != 44100U ||
            flac_chunk->format.channels != 1U || flac_chunk->samples.size() != 16U ||
            !std::all_of(flac_chunk->samples.begin(), flac_chunk->samples.end(),
                [](float value) { return std::abs(value - (5.0F / 128.0F)) <= 0.00001F; })) {
            std::cerr << "Matroska FLAC packet decode failed: " << error << "\n";
            result = 1;
        }

        flac_frame.back() ^= 1U;
        {
            std::ofstream corrupt(flac_path, std::ios::binary | std::ios::trunc);
            corrupt.write(reinterpret_cast<const char*>(flac_frame.data()),
                          static_cast<std::streamsize>(flac_frame.size()));
        }
        aurel::io::FileReader corrupt_reader(flac_path);
        if (aurel::audio::decode_pcm_audio_packet(
                corrupt_reader, track, packet, error)) {
            std::cerr << "FLAC pipeline accepted a corrupt frame CRC.\n";
            result = 1;
        }

        track.codec = "A_AAC";
        packet.codec = track.codec;
        if (aurel::audio::decode_pcm_audio_packet(file, track, packet, error)) {
            std::cerr << "Compressed codec was incorrectly accepted as PCM.\n";
            result = 1;
        }
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        result = 1;
    }
    std::remove(path.c_str());
    std::remove(flac_path.c_str());
    if (result == 0) std::cout << "PCM audio pipeline tests passed\n";
    return result;
}
