#pragma once
#include <cstdint>
#include <optional>

namespace aurel::audio {
// Deterministic media timeline driven by frames confirmed as consumed by the
// audio backend. It is not a wall clock: the backend must report consumed frames.
class AudioSampleClock {
public:
    [[nodiscard]] bool start(std::int64_t media_time_ns, std::uint32_t sample_rate) noexcept;
    [[nodiscard]] bool advance(std::uint64_t consumed_frames) noexcept;
    void reset() noexcept;

    [[nodiscard]] bool is_started() const noexcept { return started_; }
    [[nodiscard]] std::uint64_t consumed_frames() const noexcept { return consumed_frames_; }
    [[nodiscard]] std::optional<std::int64_t> position_ns() const noexcept;

private:
    std::int64_t origin_ns_{};
    std::uint32_t sample_rate_{};
    std::uint64_t consumed_frames_{};
    bool started_{};
};
}
