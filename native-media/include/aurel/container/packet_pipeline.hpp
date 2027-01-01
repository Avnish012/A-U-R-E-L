#pragma once
#include "aurel/container/matroska_demuxer.hpp"
#include "aurel/container/media_packet_queue.hpp"
#include "aurel/container/mp4_demuxer.hpp"
namespace aurel::container {
// Feeds the bounded queue from Matroska. The caller owns queue shutdown.
[[nodiscard]] inline bool demux_matroska_to_queue(
 const aurel::io::FileReader& file,const MediaInfo& media,MediaPacketQueue& queue){
 return visit_matroska_packets(file,media,[&](const MediaPacket& packet){return queue.push(packet);});
}
// Feeds indexed MP4 samples to the bounded queue. Run a consumer concurrently
// when the queue may fill; the caller owns queue shutdown.
[[nodiscard]] inline bool demux_mp4_to_queue(const MediaInfo& media,MediaPacketQueue& queue){
 return visit_mp4_packets(media,[&](const MediaPacket& packet){return queue.push(packet);});
}
}
