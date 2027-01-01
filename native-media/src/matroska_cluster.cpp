#include "aurel/container/matroska_cluster.hpp"
#include <bit>
#include <limits>
#include <algorithm>
#include <utility>
#include <span>
#include <vector>

namespace aurel::container {
namespace {
bool vint(const aurel::io::FileReader& f,std::uint64_t& p,std::uint64_t end,
          std::uint64_t& value,std::size_t& length,bool marker){
 if(p>=end)return false;
 std::uint8_t first{};
 if(!f.read_at(p,std::span<std::uint8_t>(&first,1))||first==0)return false;
 std::uint8_t mask=0x80;length=1;while((first&mask)==0&&length<=8){mask>>=1U;++length;}
 if(length>8||length>end-p)return false;
 std::vector<std::uint8_t> bytes(length);if(!f.read_at(p,bytes))return false;
 value=marker?bytes[0]:std::uint64_t(bytes[0]&static_cast<std::uint8_t>(mask-1U));
 for(std::size_t i=1;i<length;++i)value=(value<<8U)|bytes[i];
 p+=length;return true;
}
bool read_uint(const aurel::io::FileReader& f,std::uint64_t p,std::uint64_t n,std::uint64_t& value){
 if(n==0||n>8||p>f.size()||n>f.size()-p)return false;
 std::vector<std::uint8_t> bytes(static_cast<std::size_t>(n));if(!f.read_at(p,bytes))return false;
 value=0;for(auto b:bytes)value=(value<<8U)|b;return true;
}
bool read_signed(const aurel::io::FileReader& f,std::uint64_t p,std::uint64_t n,std::int64_t& value){
 std::uint64_t raw=0;if(n==0||n>8||!read_uint(f,p,n,raw))return false;
 if(n<8&&(raw&(std::uint64_t{1}<<(n*8U-1U))))raw|=(~std::uint64_t{0})<<(n*8U);
 value=std::bit_cast<std::int64_t>(raw);return true;
}
struct PendingGroup {std::optional<MatroskaBlock> block;std::optional<std::uint64_t> duration;bool has_reference{};};
}
bool normalize_matroska_cluster_timestamps(MatroskaClusterInfo& cluster,std::uint64_t scale){
 if(scale==0||cluster.timecode>static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))return false;
 for(auto& packet:cluster.packets){
  const auto ticks=packet.timestamp;
  if(ticks>0&&static_cast<std::uint64_t>(ticks)>static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())/scale)return false;
  if(ticks<0&&ticks<std::numeric_limits<std::int64_t>::min()/static_cast<std::int64_t>(std::min<std::uint64_t>(scale,static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))))return false;
  packet.timestamp_ns=ticks*static_cast<std::int64_t>(scale);
  if(packet.duration){if(*packet.duration>std::numeric_limits<std::uint64_t>::max()/scale)return false;packet.duration_ns=*packet.duration*scale;}
 }
 cluster.timecode_scale_ns=scale;return true;
}
std::optional<MatroskaClusterInfo> parse_matroska_cluster(const aurel::io::FileReader& file,
 std::uint64_t payload_offset,std::uint64_t payload_size){
 if(payload_offset>file.size()||payload_size>file.size()-payload_offset)return std::nullopt;
 const auto end=payload_offset+payload_size;auto p=payload_offset;MatroskaClusterInfo cluster;bool has_timecode=false;
 while(p<end){
  std::uint64_t id=0,size=0;std::size_t id_len=0,size_len=0;
  if(!vint(file,p,end,id,id_len,true)||!vint(file,p,end,size,size_len,false)||size>end-p)return std::nullopt;
  const auto data=p,element_end=p+size;
  if(id==0xE7){if(!read_uint(file,data,size,cluster.timecode))return std::nullopt;has_timecode=true;}
  else if(id==0xA3){
   auto block=parse_matroska_block(file,data,size);if(!block)return std::nullopt;
   cluster.packets.push_back({std::move(*block),0,std::nullopt,false,true});
  }else if(id==0xA0){
   PendingGroup group;auto q=data;
   while(q<element_end){
    std::uint64_t child_id=0,child_size=0;std::size_t child_id_len=0,child_size_len=0;
    if(!vint(file,q,element_end,child_id,child_id_len,true)||!vint(file,q,element_end,child_size,child_size_len,false)||child_size>element_end-q)return std::nullopt;
    const auto child_data=q;
    if(child_id==0xA1){auto block=parse_matroska_block(file,child_data,child_size);if(!block)return std::nullopt;group.block=std::move(*block);}
    else if(child_id==0x9B){std::uint64_t d=0;if(!read_uint(file,child_data,child_size,d))return std::nullopt;group.duration=d;}
    else if(child_id==0xFB){std::int64_t ref=0;if(!read_signed(file,child_data,child_size,ref))return std::nullopt;group.has_reference=true;}
    q+=child_size;
   }
   if(group.block)cluster.packets.push_back({std::move(*group.block),0,group.duration,!group.has_reference,false});
  }
  p=element_end;
 }
 if(!has_timecode)return std::nullopt;
 if(cluster.timecode>static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))return std::nullopt;
 for(auto& packet:cluster.packets){
  const auto rel=static_cast<std::int64_t>(packet.block.relative_timecode);
  const auto base=static_cast<std::int64_t>(cluster.timecode);
  if((rel>0&&base>std::numeric_limits<std::int64_t>::max()-rel)||
     (rel<0&&base<std::numeric_limits<std::int64_t>::min()-rel))return std::nullopt;
  packet.timestamp=base+rel;
  if(packet.from_simple_block)packet.keyframe=packet.block.keyframe_flag;
 }
 return cluster;
}
}
