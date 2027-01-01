#pragma once
#include "aurel/container/media_info.hpp"
#include "aurel/container/media_packet.hpp"
#include "aurel/io/file_reader.hpp"
#include <functional>
namespace aurel::container {
// Emits one packet per Matroska Block while retaining only the current Cluster.
[[nodiscard]] bool visit_matroska_packets(
 const aurel::io::FileReader& file,const MediaInfo& media,
 const std::function<bool(const MediaPacket&)>& visitor);
}
