#include "aurel/audio/audio_sample_clock.hpp"
#include <limits>

namespace aurel::audio {
bool AudioSampleClock::start(std::int64_t media_time_ns, std::uint32_t sample_rate) noexcept {
    if (sample_rate < 8000U || sample_rate > 384000U) return false;
    origin_ns_ = media_time_ns;
    sample_rate_ = sample_rate;
    consumed_frames_ = 0;
    started_ = true;
    return true;
}

bool AudioSampleClock::advance(std::uint64_t frames) noexcept {
    if (!started_ || frames > std::numeric_limits<std::uint64_t>::max() - consumed_frames_) return false;
    const auto next = consumed_frames_ + frames;
    const auto seconds = next / sample_rate_;
    const auto remainder = next % sample_rate_;
    constexpr std::uint64_t billion = 1000000000ULL;
    if (seconds > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) / billion) return false;
    const auto whole = seconds * billion;
    const auto fraction = (remainder * billion) / sample_rate_;
    if (whole > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) - fraction) return false;
    const auto delta = static_cast<std::int64_t>(whole + fraction);
    if (origin_ns_ > std::numeric_limits<std::int64_t>::max() - delta) return false;
    consumed_frames_ = next;
    return true;
}

void AudioSampleClock::reset() noexcept {
    origin_ns_ = 0;
    sample_rate_ = 0;
    consumed_frames_ = 0;
    started_ = false;
}

std::optional<std::int64_t> AudioSampleClock::position_ns() const noexcept {
    if (!started_) return std::nullopt;
    const auto seconds = consumed_frames_ / sample_rate_;
    const auto remainder = consumed_frames_ % sample_rate_;
    constexpr std::uint64_t billion = 1000000000ULL;
    if (seconds > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) / billion) return std::nullopt;
    const auto whole = seconds * billion;
    const auto fraction = (remainder * billion) / sample_rate_;
    if (whole > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) - fraction) return std::nullopt;
    const auto delta = static_cast<std::int64_t>(whole + fraction);
    if (origin_ns_ > std::numeric_limits<std::int64_t>::max() - delta) return std::nullopt;
    return origin_ns_ + delta;
}
}
