#pragma once
#include "aurel/container/media_info.hpp"
#include "aurel/container/media_packet.hpp"
#include <functional>
namespace aurel::container {
// Emits indexed MP4 samples as common MediaPacket records.
[[nodiscard]] bool visit_mp4_packets(
 const MediaInfo& media,const std::function<bool(const MediaPacket&)>& visitor);
}
