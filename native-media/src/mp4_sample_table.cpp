#include "aurel/container/media_info.hpp"
#include <algorithm>
#include <limits>

namespace aurel::container {
std::optional<SampleLocation> Mp4SampleTable::locate(std::uint32_t index) const {
 if(index>=sample_count||chunk_offsets.empty()||sample_to_chunk.empty()||sample_prefix_offsets.size()!=static_cast<std::size_t>(sample_count)+1U)return std::nullopt;
 const auto sample_size=default_sample_size?default_sample_size:(index<sample_sizes.size()?sample_sizes[index]:0U);
 if(sample_size==0)return std::nullopt;

 std::uint64_t sample_base=0,byte_offset=0;
 std::size_t mapping=0;
 bool found=false;
 for(std::size_t chunk=0;chunk<chunk_offsets.size();++chunk){
  const auto chunk_number=static_cast<std::uint64_t>(chunk)+1U;
  while(mapping+1U<sample_to_chunk.size()&&sample_to_chunk[mapping+1U].first_chunk<=chunk_number)++mapping;
  const auto& entry=sample_to_chunk[mapping];
  if(entry.first_chunk>chunk_number||entry.samples_per_chunk==0)return std::nullopt;
  const auto chunk_end=sample_base+entry.samples_per_chunk;
  if(index<chunk_end){
   if(index<sample_base)return std::nullopt;
   const auto local_prefix=sample_prefix_offsets[index]-sample_prefix_offsets[static_cast<std::size_t>(sample_base)];
   if(chunk_offsets[chunk]>std::numeric_limits<std::uint64_t>::max()-local_prefix)return std::nullopt;
   byte_offset=chunk_offsets[chunk]+local_prefix;found=true;break;
  }
  sample_base=chunk_end;
  if(sample_base>=sample_count)break;
 }
 if(!found)return std::nullopt;

 std::int64_t dts=0;std::uint32_t duration=0;std::uint64_t time_sample=0;
 const auto add_ticks=[&dts](std::uint64_t count,std::uint32_t delta){
  if(delta!=0&&count>static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())/delta)return false;
  const auto increment=static_cast<std::int64_t>(count*delta);
  if(dts>std::numeric_limits<std::int64_t>::max()-increment)return false;
  dts+=increment;return true;
 };
 for(const auto& run:decode_time_runs){
  if(index<time_sample+run.sample_count){if(!add_ticks(index-time_sample,run.sample_delta))return std::nullopt;duration=run.sample_delta;break;}
  if(!add_ticks(run.sample_count,run.sample_delta))return std::nullopt;
  time_sample+=run.sample_count;
 }
 if(duration==0)return std::nullopt;
 std::int64_t composition=0;std::uint64_t composition_sample=0;
 for(const auto& run:composition_time_runs){
  if(index<composition_sample+run.sample_count){composition=run.offset;break;}
  composition_sample+=run.sample_count;
 }
 if((composition>0&&dts>std::numeric_limits<std::int64_t>::max()-composition)||
    (composition<0&&dts<std::numeric_limits<std::int64_t>::min()-composition))return std::nullopt;
 const auto pts=dts+composition;
 const bool sync=!has_sync_table||std::binary_search(sync_samples.begin(),sync_samples.end(),index+1U);
 return SampleLocation{index,byte_offset,sample_size,dts,pts,duration,sync};
}
}
