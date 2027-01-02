#include "aurel/audio/audio_output.hpp"

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <ksmedia.h>
#include <algorithm>
#include <chrono>
#include <cstring>
#include <limits>
#include <thread>

#pragma comment(lib, "ole32.lib")

namespace aurel::audio {
namespace {
template <typename T>
void release_com(T*& value) noexcept {
    if (value) {
        value->Release();
        value = nullptr;
    }
}

class WasapiAudioOutput final : public AudioOutput {
public:
    ~WasapiAudioOutput() override { stop(); }

    bool start(AudioFormat format, std::string& error) override {
        stop();
        if (!format.valid()) {
            error = "Invalid audio format.";
            return false;
        }

        const HRESULT com_result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        if (FAILED(com_result)) {
            error = "Unable to initialize Windows COM for audio output.";
            return false;
        }
        com_initialized_ = true;

        IMMDeviceEnumerator* enumerator = nullptr;
        HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr,
                                      CLSCTX_ALL, IID_PPV_ARGS(&enumerator));
        if (SUCCEEDED(hr)) hr = enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device_);
        release_com(enumerator);
        if (FAILED(hr)) {
            error = "Unable to find the default Windows audio output device.";
            stop();
            return false;
        }

        hr = device_->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
                               reinterpret_cast<void**>(&client_));
        if (FAILED(hr)) {
            error = "Unable to open the Windows audio client.";
            stop();
            return false;
        }

        WAVEFORMATEX wave{};
        wave.wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
        wave.nChannels = static_cast<WORD>(format.channels);
        wave.nSamplesPerSec = format.sample_rate;
        wave.wBitsPerSample = 32;
        wave.nBlockAlign = static_cast<WORD>(format.channels * sizeof(float));
        wave.nAvgBytesPerSec = wave.nSamplesPerSec * wave.nBlockAlign;

        WAVEFORMATEX* closest = nullptr;
        hr = client_->IsFormatSupported(AUDCLNT_SHAREMODE_SHARED, &wave, &closest);
        if (closest) CoTaskMemFree(closest);
        if (hr != S_OK) {
            error = "The Windows audio device does not support this exact float32 sample rate/channel format.";
            stop();
            return false;
        }

        hr = client_->Initialize(AUDCLNT_SHAREMODE_SHARED,
                                 AUDCLNT_STREAMFLAGS_NOPERSIST,
                                 1000000, 0, &wave, nullptr);
        if (FAILED(hr)) {
            error = "Unable to initialize the Windows shared-mode audio stream.";
            stop();
            return false;
        }
        hr = client_->GetBufferSize(&buffer_frames_);
        if (SUCCEEDED(hr)) hr = client_->GetService(IID_PPV_ARGS(&render_));
        if (SUCCEEDED(hr)) hr = client_->GetService(IID_PPV_ARGS(&clock_));
        if (SUCCEEDED(hr)) hr = clock_->GetFrequency(&clock_frequency_);
        if (FAILED(hr) || clock_frequency_ == 0) {
            error = "Unable to acquire the Windows audio render buffer or hardware clock.";
            stop();
            return false;
        }
        hr = client_->Start();
        if (FAILED(hr)) {
            error = "Unable to start the Windows audio device.";
            stop();
            return false;
        }
        clock_origin_ = 0;
        clock_origin_set_ = false;
        sample_rate_ = format.sample_rate;
        channels_ = format.channels;
        running_ = true;
        error.clear();
        return true;
    }

    bool write(std::span<const float> samples, std::string& error) override {
        if (!running_ || !client_ || !render_) {
            error = "Audio output is not running.";
            return false;
        }
        if (channels_ == 0U || samples.size() % channels_ != 0U) {
            error = "Audio data does not contain complete interleaved frames.";
            return false;
        }

        std::size_t cursor = 0;
        const std::size_t total_frames = samples.size() / channels_;
        while (cursor < total_frames) {
            UINT32 padding = 0;
            HRESULT hr = client_->GetCurrentPadding(&padding);
            if (FAILED(hr)) {
                error = "Unable to query the Windows audio buffer.";
                stop();
                return false;
            }
            const UINT32 available = buffer_frames_ > padding ? buffer_frames_ - padding : 0U;
            if (available == 0U) {
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
                continue;
            }
            const auto remaining = total_frames - cursor;
            const UINT32 frames = static_cast<UINT32>(std::min<std::size_t>(remaining, available));
            if (!clock_origin_set_) {
                UINT64 qpc_position = 0;
                hr = clock_->GetPosition(&clock_origin_, &qpc_position);
                if (FAILED(hr)) {
                    error = "Unable to establish the Windows audio clock origin.";
                    return false;
                }
                clock_origin_set_ = true;
            }
            BYTE* destination = nullptr;
            hr = render_->GetBuffer(frames, &destination);
            if (FAILED(hr)) {
                error = "Unable to acquire a Windows audio buffer.";
                stop();
                return false;
            }
            const std::size_t sample_count = static_cast<std::size_t>(frames) * channels_;
            std::memcpy(destination, samples.data() + cursor * channels_, sample_count * sizeof(float));
            hr = render_->ReleaseBuffer(frames, 0);
            if (FAILED(hr)) {
                error = "Unable to submit audio samples to Windows.";
                stop();
                return false;
            }
            cursor += frames;
        }
        error.clear();
        return true;
    }

    bool get_played_frames(std::uint64_t& frames, std::string& error) override {
        frames = 0;
        if (!running_ || !clock_ || !clock_origin_set_ || clock_frequency_ == 0 || sample_rate_ == 0) {
            error = "Windows audio clock is not running.";
            return false;
        }
        UINT64 position = 0;
        UINT64 qpc_position = 0;
        const HRESULT hr = clock_->GetPosition(&position, &qpc_position);
        if (FAILED(hr) || position < clock_origin_) {
            error = "Unable to query the Windows hardware playback clock.";
            return false;
        }
        const UINT64 ticks = position - clock_origin_;
        const UINT64 whole_seconds = ticks / clock_frequency_;
        const UINT64 remainder = ticks % clock_frequency_;
        if (whole_seconds > std::numeric_limits<UINT64>::max() / sample_rate_ ||
            remainder > std::numeric_limits<UINT64>::max() / sample_rate_) {
            error = "Windows audio clock position overflow.";
            return false;
        }
        const UINT64 whole_frames = whole_seconds * sample_rate_;
        const UINT64 partial_frames = (remainder * sample_rate_) / clock_frequency_;
        if (whole_frames > std::numeric_limits<UINT64>::max() - partial_frames) {
            error = "Windows audio clock position overflow.";
            return false;
        }
        frames = whole_frames + partial_frames;
        error.clear();
        return true;
    }

    void stop() noexcept override {
        running_ = false;
        if (client_) client_->Stop();
        release_com(clock_);
        release_com(render_);
        release_com(client_);
        release_com(device_);
        buffer_frames_ = 0;
        channels_ = 0;
        sample_rate_ = 0;
        clock_frequency_ = 0;
        clock_origin_ = 0;
        clock_origin_set_ = false;
        if (com_initialized_) {
            CoUninitialize();
            com_initialized_ = false;
        }
    }

    [[nodiscard]] bool is_running() const noexcept override { return running_; }

private:
    IMMDevice* device_{};
    IAudioClient* client_{};
    IAudioRenderClient* render_{};
    IAudioClock* clock_{};
    UINT32 buffer_frames_{};
    std::uint32_t channels_{};
    std::uint32_t sample_rate_{};
    UINT64 clock_frequency_{};
    UINT64 clock_origin_{};
    bool clock_origin_set_{};
    bool com_initialized_{};
    bool running_{};
};
}

std::unique_ptr<AudioOutput> create_default_audio_output() {
    return std::make_unique<WasapiAudioOutput>();
}
}
