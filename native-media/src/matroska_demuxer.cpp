#include "aurel/container/matroska_demuxer.hpp"
#include <algorithm>
#include "aurel/container/matroska_segment.hpp"
#include <limits>
namespace aurel::container {
bool visit_matroska_packets(const aurel::io::FileReader& file,const MediaInfo& media,
 const std::function<bool(const MediaPacket&)>& visitor){
 if(!visitor||media.container.find("Matroska")==std::string::npos||media.matroska_timecode_scale_ns==0)return false;
 return visit_matroska_clusters(file,[&](const MatroskaClusterInfo& source){
  auto cluster=source;
  if(!normalize_matroska_cluster_timestamps(cluster,media.matroska_timecode_scale_ns))return false;
  for(const auto& packet:cluster.packets){
   const auto track=std::find_if(media.tracks.begin(),media.tracks.end(),[&](const TrackInfo& t){return t.number==packet.block.track_number;});
   if(track==media.tracks.end())continue;
   MediaPacket out;out.track_id=track->number;out.kind=track->kind;out.codec=track->codec;
   out.timestamp_ns=packet.timestamp_ns;out.keyframe=packet.keyframe;out.frames=packet.block.frames;
   if(packet.duration_ns){out.duration_ns=*packet.duration_ns;out.has_duration=true;}
   else if(track->default_duration_ns){out.duration_ns=track->default_duration_ns;out.has_duration=true;}
   if(!visitor(out))return false;
  }
  return true;
 });
}
}
