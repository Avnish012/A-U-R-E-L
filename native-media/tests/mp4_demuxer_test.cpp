#include "aurel/container/mp4_demuxer.hpp"
#include "aurel/container/packet_pipeline.hpp"
#include <iostream>
int main(){
 aurel::container::MediaInfo media;media.container="MP4 / ISO-BMFF";
 aurel::container::TrackInfo track;track.number=7;track.kind=aurel::container::TrackKind::video;track.codec="avc1";track.time_scale=1000;
 aurel::container::Mp4SampleTable table;table.sample_count=2;table.sample_sizes={5,6};table.chunk_offsets={100};
 table.sample_to_chunk={{1,2,1}};table.decode_time_runs={{2,1000}};table.composition_time_runs={{2,100}};
 table.sync_samples={1};table.has_sync_table=true;table.sample_prefix_offsets={0,5,11};track.mp4_samples=table;media.tracks.push_back(track);
 std::size_t count=0;const bool ok=aurel::container::visit_mp4_packets(media,[&](const aurel::container::MediaPacket& p){
  ++count;if(p.track_id!=7||p.kind!=aurel::container::TrackKind::video||p.codec!="avc1"||
   p.file_offset!=100+(count==1?0:5)||p.size!=(count==1?5U:6U)||
   p.timestamp_ns!=(count==1?100000000LL:1100000000LL)||p.duration_ns!=1000000000ULL||
   !p.has_duration||p.keyframe!=(count==1)||!p.frames.empty())return false;return true;
 });
 if(!ok||count!=2){std::cerr<<"MP4 packet visitor test failed\n";return 1;}
 aurel::container::MediaPacketQueue queue(4,32);if(!demux_mp4_to_queue(media,queue)){std::cerr<<"MP4 queue pipeline failed\n";return 1;}auto queued1=queue.pop();auto queued2=queue.pop();if(!queued1||!queued2||queued1->track_id!=7||queued1->size!=5||queued2->size!=6){std::cerr<<"MP4 queue packet order failed\n";return 1;}queue.close();
 std::cout<<"MP4 sample-to-packet tests passed\n";return 0;
}
