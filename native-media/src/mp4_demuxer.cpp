#include "aurel/container/mp4_demuxer.hpp"
#include <cmath>
#include <limits>
#include <string>
namespace aurel::container {
namespace {
bool to_nanoseconds(std::int64_t ticks,std::uint32_t scale,std::int64_t& out){
 if(scale==0)return false;
 const long double value=static_cast<long double>(ticks)*1000000000.0L/static_cast<long double>(scale);
 if(value>static_cast<long double>(std::numeric_limits<std::int64_t>::max())||
    value<static_cast<long double>(std::numeric_limits<std::int64_t>::min()))return false;
 out=static_cast<std::int64_t>(value);return true;
}
bool duration_nanoseconds(std::uint32_t ticks,std::uint32_t scale,std::uint64_t& out){
 if(scale==0)return false;
 const auto value=static_cast<long double>(ticks)*1000000000.0L/static_cast<long double>(scale);
 if(value>static_cast<long double>(std::numeric_limits<std::uint64_t>::max()))return false;
 out=static_cast<std::uint64_t>(value);return true;
}
}
bool visit_mp4_packets(const MediaInfo& media,const std::function<bool(const MediaPacket&)>& visitor){
 if(!visitor||media.container.find("MP4")==std::string::npos)return false;
 for(const auto& track:media.tracks){
  if(!track.mp4_samples||track.time_scale==0)continue;
  const auto& table=*track.mp4_samples;
  for(std::uint32_t i=0;i<table.sample_count;++i){
   const auto sample=table.locate(i);if(!sample)return false;
   MediaPacket packet;packet.track_id=track.number;packet.kind=track.kind;packet.codec=track.codec;
   packet.file_offset=sample->offset;packet.size=sample->size;packet.keyframe=sample->is_sync;
   if(!to_nanoseconds(sample->pts,track.time_scale,packet.timestamp_ns)||
      !duration_nanoseconds(sample->duration,track.time_scale,packet.duration_ns))return false;
   packet.has_duration=true;
   if(!visitor(packet))return false;
  }
 }
 return true;
}
}
