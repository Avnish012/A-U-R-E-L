#include "aurel/container/matroska_block.hpp"
#include <array>
#include <bit>
#include <limits>
#include <span>
#include <vector>

namespace aurel::container {
namespace {
bool read_vint(const aurel::io::FileReader& file,std::uint64_t& pos,std::uint64_t end,
               std::uint64_t& value,std::size_t& length,bool keep_marker){
 if(pos>=end)return false;
 std::uint8_t first{};if(!file.read_at(pos,std::span<std::uint8_t>(&first,1))||first==0)return false;
 std::uint8_t mask=0x80;length=1;
 while((first&mask)==0&&length<=8){mask>>=1U;++length;}
 if(length>8||length>end-pos)return false;
 std::vector<std::uint8_t> bytes(length);if(!file.read_at(pos,bytes))return false;
 value=keep_marker?bytes[0]:std::uint64_t(bytes[0]&static_cast<std::uint8_t>(mask-1U));
 for(std::size_t i=1;i<length;++i)value=(value<<8U)|bytes[i];
 pos+=length;return true;
}
bool read_byte(const aurel::io::FileReader& f,std::uint64_t& p,std::uint64_t end,std::uint8_t& v){
 if(p>=end||!f.read_at(p,std::span<std::uint8_t>(&v,1)))return false;
 ++p;return true;
}
}
std::optional<MatroskaBlock> parse_matroska_block(const aurel::io::FileReader& file,
 std::uint64_t payload_offset,std::uint64_t payload_size){
 if(payload_offset>file.size()||payload_size>file.size()-payload_offset||payload_size<4)return std::nullopt;
 const auto end=payload_offset+payload_size;auto pos=payload_offset;
 MatroskaBlock block;[[maybe_unused]] std::size_t track_vint=0;std::uint64_t track=0;
 if(!read_vint(file,pos,end,track,track_vint,false)||track==0||end-pos<3)return std::nullopt;
 block.track_number=track;
 std::array<std::uint8_t,3> header{};
 if(!file.read_at(pos,header))return std::nullopt;
 const auto raw_time=static_cast<std::uint16_t>((std::uint16_t(header[0])<<8U)|header[1]);
 block.relative_timecode=std::bit_cast<std::int16_t>(raw_time);
 block.flags=header[2];pos+=3;
 block.keyframe_flag=(block.flags&0x80U)!=0;
 block.invisible=(block.flags&0x08U)!=0;
 block.discardable=(block.flags&0x01U)!=0;
 const auto lace=(block.flags>>1U)&0x03U;
 block.lacing=lace==0?MatroskaLacing::none:lace==1?MatroskaLacing::xiph:lace==2?MatroskaLacing::fixed:MatroskaLacing::ebml;
 if(lace==0){block.frames.push_back({pos,end-pos});return block;}
 std::uint8_t count_minus_one{};if(!read_byte(file,pos,end,count_minus_one))return std::nullopt;
 const auto frame_count=static_cast<std::size_t>(count_minus_one)+1U;
 if(frame_count<2||frame_count>256)return std::nullopt;
 std::vector<std::uint64_t> sizes;sizes.reserve(frame_count);
 if(lace==1){
  std::uint64_t used=0;
  for(std::size_t i=0;i+1<frame_count;++i){
   std::uint64_t frame_size=0;std::uint8_t part{};
   do{if(!read_byte(file,pos,end,part)||frame_size>std::numeric_limits<std::uint64_t>::max()-part)return std::nullopt;frame_size+=part;}while(part==255);
   if(used>std::numeric_limits<std::uint64_t>::max()-frame_size)return std::nullopt;
   used+=frame_size;sizes.push_back(frame_size);
  }
  if(used>end-pos)return std::nullopt;
  sizes.push_back(end-pos-used);
 }else if(lace==2){
  const auto remaining=end-pos;if(remaining%frame_count!=0)return std::nullopt;
  const auto each=remaining/frame_count;for(std::size_t i=0;i<frame_count;++i)sizes.push_back(each);
 }else{
  std::uint64_t first=0;std::size_t first_len=0;
  if(!read_vint(file,pos,end,first,first_len,false))return std::nullopt;
  if(first>static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))return std::nullopt;
  sizes.push_back(first);std::uint64_t used=first;
  for(std::size_t i=1;i+1<frame_count;++i){
   std::uint64_t encoded=0;std::size_t len=0;if(!read_vint(file,pos,end,encoded,len,false)||len>8)return std::nullopt;
   const auto bits=7U*static_cast<unsigned>(len);const auto bias=(std::uint64_t{1}<<(bits-1U))-1U;
   const auto delta=static_cast<std::int64_t>(encoded)-static_cast<std::int64_t>(bias);
   const auto previous=static_cast<std::int64_t>(sizes.back());
   if((delta<0&&previous< -delta)||(delta>0&&previous>std::numeric_limits<std::int64_t>::max()-delta))return std::nullopt;
   const auto next=previous+delta;if(next<0)return std::nullopt;
   const auto value=static_cast<std::uint64_t>(next);
   if(used>std::numeric_limits<std::uint64_t>::max()-value)return std::nullopt;
   used+=value;sizes.push_back(value);
  }
  if(used>end-pos)return std::nullopt;
  sizes.push_back(end-pos-used);
 }
 std::uint64_t cursor=pos;
 for(const auto size:sizes){
  if(size>end-cursor)return std::nullopt;
  block.frames.push_back({cursor,size});cursor+=size;
 }
 if(cursor!=end)return std::nullopt;
 return block;
}
}
