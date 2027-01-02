#include "aurel/container/inspector.hpp"
#include "aurel/codec/aac_audio_specific_config.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <string_view>
#include <vector>

namespace aurel::container {
namespace {
using io::FileReader;
std::uint32_t u32(const std::uint8_t* p){return (std::uint32_t(p[0])<<24U)|(std::uint32_t(p[1])<<16U)|(std::uint32_t(p[2])<<8U)|p[3];}
std::uint64_t u64(const std::uint8_t* p){return (std::uint64_t(u32(p))<<32U)|u32(p+4);}
std::string text(const std::vector<std::uint8_t>& b){return std::string(b.begin(),b.end());}
std::string lang15(std::uint16_t v){
 std::string s(3,'u');for(int i=2;i>=0;--i){const auto ch=static_cast<char>(((v>>(i*5))&31U)+0x60U);s[static_cast<std::size_t>(2-i)]=(ch>='a'&&ch<='z')?ch:'u';}return s;
}
bool read_bytes(const FileReader& f,std::uint64_t p,std::size_t n,std::vector<std::uint8_t>& b){
 if(p>f.size()||n>f.size()-p)return false;
 b.resize(n);return f.read_at(p,b);
}
struct Box {std::uint64_t start{},payload{},end{};std::string type;};
bool box_at(const FileReader& f,std::uint64_t p,std::uint64_t parent_end,Box& b){
 if(p>parent_end||parent_end-p<8)return false;
 std::vector<std::uint8_t> h;
 if(!read_bytes(f,p,8,h))return false;
 std::uint64_t n=u32(h.data());std::uint64_t head=8;
 b.type.assign(reinterpret_cast<const char*>(h.data()+4),4);
 if(n==1){if(parent_end-p<16||!read_bytes(f,p,16,h))return false;n=u64(h.data()+8);head=16;}
 else if(n==0)n=parent_end-p;
 if(n<head||n>parent_end-p)return false;
 b.start=p;b.payload=p+head;b.end=p+n;return true;
}
void finalize_mp4_track(TrackInfo& track){
 if(!track.mp4_samples)return;
 auto& table=*track.mp4_samples;
 if(table.sample_count==0)return;
 if(table.default_sample_size==0&&table.sample_sizes.size()!=table.sample_count)return;
 table.sample_prefix_offsets.clear();table.sample_prefix_offsets.reserve(static_cast<std::size_t>(table.sample_count)+1U);
 table.sample_prefix_offsets.push_back(0);
 for(std::uint32_t i=0;i<table.sample_count;++i){
  const auto size=table.default_sample_size?table.default_sample_size:table.sample_sizes[i];
  const auto previous=table.sample_prefix_offsets.back();
  if(previous>std::numeric_limits<std::uint64_t>::max()-size){table.sample_prefix_offsets.clear();return;}
  table.sample_prefix_offsets.push_back(previous+size);
 }
}

bool read_descriptor_length(std::span<const std::uint8_t> data, std::size_t& pos,
                            std::size_t& length) {
 length = 0;
 for (unsigned i = 0; i < 4U; ++i) {
  if (pos >= data.size()) return false;
  const auto byte = data[pos++];
  if (length > (std::numeric_limits<std::size_t>::max() >> 7U)) return false;
  length = (length << 7U) | static_cast<std::size_t>(byte & 0x7FU);
  if ((byte & 0x80U) == 0U) return length <= data.size() - pos;
 }
 return false;
}
bool find_aac_decoder_specific_info(std::span<const std::uint8_t> data,
                                    std::vector<std::uint8_t>& config) {
 if (data.size() < 4U) return false; // ESDS FullBox header
 data = data.subspan(4U);
 std::size_t pos = 0;
 while (pos < data.size()) {
  const auto tag = data[pos++];
  std::size_t length{};
  if (!read_descriptor_length(data, pos, length)) return false;
  const auto end = pos + length;
  if (tag == 0x03U) {
   if (length < 3U) return false;
   pos += 2U; // ES_ID
   const auto flags = data[pos++];
   if ((flags & 0x80U) != 0U) { if (end - pos < 2U) return false; pos += 2U; }
   if ((flags & 0x40U) != 0U) {
    if (pos >= end) return false;
    const auto url_length = data[pos++];
    if (url_length > end - pos) return false;
    pos += url_length;
   }
   if ((flags & 0x20U) != 0U) { if (end - pos < 2U) return false; pos += 2U; }
   while (pos < end) {
    const auto nested_tag = data[pos++];
    std::size_t nested_length{};
    if (!read_descriptor_length(data.first(end), pos, nested_length)) return false;
    const auto nested_end = pos + nested_length;
    if (nested_tag == 0x04U) {
     if (nested_length < 13U) return false;
     pos += 13U; // DecoderConfigDescriptor fixed fields
     while (pos < nested_end) {
      const auto decoder_tag = data[pos++];
      std::size_t decoder_length{};
      if (!read_descriptor_length(data.first(nested_end), pos, decoder_length)) return false;
      if (decoder_length > nested_end - pos) return false;
      if (decoder_tag == 0x05U) {
       config.assign(data.begin() + static_cast<std::ptrdiff_t>(pos),
                     data.begin() + static_cast<std::ptrdiff_t>(pos + decoder_length));
       return !config.empty();
      }
      pos += decoder_length;
     }
    }
    pos = nested_end;
   }
   return false;
  }
  pos = end;
 }
 return false;
}
void apply_aac_track_config(TrackInfo& track) {
 if (track.kind != TrackKind::audio ||
     (track.codec != "mp4a" && track.codec != "A_AAC" &&
      track.codec != "A_AAC/MPEG2/LC" && track.codec != "A_AAC/MPEG4/LC")) return;
 const auto parsed = codec::parse_aac_audio_specific_config(track.codec_private_data);
 if (!parsed) return;
 track.sample_rate = static_cast<double>(parsed->sampling_frequency);
 track.channels = parsed->channel_count;
 switch (parsed->audio_object_type) {
  case 1U: track.codec_profile = "AAC Main"; break;
  case 2U: track.codec_profile = "AAC-LC"; break;
  case 3U: track.codec_profile = "AAC SSR"; break;
  case 4U: track.codec_profile = "AAC LTP"; break;
  default: track.codec_profile = "AAC"; break;
 }
}

void parse_mp4_sample_entry_config(const FileReader& f, std::uint64_t entry_payload,
                                      std::uint64_t entry_end, TrackInfo& track) {
 // ISO-BMFF AudioSampleEntry has a 28-byte fixed section before child boxes.
 // VideoSampleEntry has a 78-byte fixed section.
 const std::uint64_t fixed_size = track.kind == TrackKind::audio ? 28U :
                                  track.kind == TrackKind::video ? 78U : entry_end - entry_payload;
 if (fixed_size > entry_end - entry_payload) return;
 for (auto p = entry_payload + fixed_size; p <= entry_end && entry_end - p >= 8U;) {
  Box child;
  if (!box_at(f, p, entry_end, child)) return;
  const auto payload_size = child.end - child.payload;
  const bool codec_config = child.type == "dfLa" || child.type == "esds" ||
      child.type == "dOps" || child.type == "alac" || child.type == "dac3" ||
      child.type == "dec3" || child.type == "avcC" || child.type == "hvcC" ||
      child.type == "av1C" || child.type == "vpcC";
  if (codec_config && payload_size <= 1024U * 1024U &&
      payload_size <= std::numeric_limits<std::size_t>::max()) {
   std::vector<std::uint8_t> raw;
   if (!read_bytes(f, child.payload, static_cast<std::size_t>(payload_size), raw)) {
    p = child.end; continue;
   }
   if (child.type == "esds") {
    std::vector<std::uint8_t> asc;
    if (find_aac_decoder_specific_info(raw, asc)) track.codec_private_data = std::move(asc);
   } else {
    track.codec_private_data = std::move(raw);
   }
  }
  p = child.end;
 }
}
void parse_mp4_children(const FileReader& f,std::uint64_t begin,std::uint64_t end,MediaInfo& out,TrackInfo* track,unsigned depth){
 if(depth>8)return;
 for(auto p=begin;p<=end&&end-p>=8;){
  Box b;if(!box_at(f,p,end,b))return;
  const auto payload_size=b.end-b.payload;
  if(b.type=="trak"){out.tracks.emplace_back();out.tracks.back().mp4_samples.emplace();parse_mp4_children(f,b.payload,b.end,out,&out.tracks.back(),depth+1);finalize_mp4_track(out.tracks.back());}
  else if(b.type=="mdia"||b.type=="minf"||b.type=="stbl"||b.type=="edts"||b.type=="dinf"||b.type=="moov"){
   parse_mp4_children(f,b.payload,b.end,out,track,depth+1);
  } else if(track&&b.type=="tkhd"){
   std::vector<std::uint8_t> v;if(read_bytes(f,b.payload,static_cast<std::size_t>(std::min<std::uint64_t>(payload_size,40)),v)&&v.size()>=20){
    const bool v1=(v[0]==1);const auto off=v1?20U:12U;if(v.size()>=off+4)track->number=u32(v.data()+off);
   }
  } else if(track&&b.type=="hdlr"){
   std::vector<std::uint8_t> v;if(read_bytes(f,b.payload,static_cast<std::size_t>(std::min<std::uint64_t>(payload_size,16)),v)&&v.size()>=12){
    const std::string h(reinterpret_cast<const char*>(v.data()+8),4);
    track->kind=h=="vide"?TrackKind::video:h=="soun"?TrackKind::audio:h=="text"||h=="subt"||h=="sbtl"?TrackKind::subtitles:TrackKind::other;
   }
  } else if(track&&b.type=="mdhd"){
   std::vector<std::uint8_t> v;if(read_bytes(f,b.payload,static_cast<std::size_t>(std::min<std::uint64_t>(payload_size,40)),v)&&v.size()>=24){
    const bool v1=v[0]==1;const auto ts_off=v1?20U:12U;const auto dur_off=v1?24U:16U;const auto lang_off=v1?32U:20U;
    if(v.size()>=lang_off+2){const auto ts=u32(v.data()+ts_off);const auto d=v1?u64(v.data()+dur_off):u32(v.data()+dur_off);
     track->time_scale=ts;
     if(ts&&d!=std::numeric_limits<std::uint64_t>::max())track->duration_ms=static_cast<std::uint64_t>((static_cast<long double>(d)*1000.0L)/ts);
     track->language=lang15(static_cast<std::uint16_t>(((v[lang_off]<<8U)|v[lang_off+1])&0x7FFFU));
    }
   }
  } else if(track&&track->mp4_samples&&b.type=="stsz"&&payload_size>=12){
   std::vector<std::uint8_t> v;if(read_bytes(f,b.payload,12,v)){
    auto& t=*track->mp4_samples;t.default_sample_size=u32(v.data()+4);t.sample_count=u32(v.data()+8);
    if(t.sample_count>10000000U){t.sample_count=0;t.sample_sizes.clear();}
    else if(t.default_sample_size==0){
     const auto bytes=static_cast<std::uint64_t>(t.sample_count)*4U;
     if(bytes<=payload_size-12U&&bytes<=std::numeric_limits<std::size_t>::max()){
      std::vector<std::uint8_t> entries;if(read_bytes(f,b.payload+12,static_cast<std::size_t>(bytes),entries)){
       t.sample_sizes.reserve(t.sample_count);
       for(std::uint32_t i=0;i<t.sample_count;++i)t.sample_sizes.push_back(u32(entries.data()+static_cast<std::size_t>(i)*4U));
      }
     }
    }
   }
  } else if(track&&track->mp4_samples&&(b.type=="stco"||b.type=="co64")&&payload_size>=8){
   std::vector<std::uint8_t> h;if(read_bytes(f,b.payload,8,h)){
    const auto count=u32(h.data()+4);const std::uint64_t stride=b.type=="co64"?8U:4U;
    if(count<=10000000U&&static_cast<std::uint64_t>(count)*stride<=payload_size-8U){
     std::vector<std::uint8_t> entries;if(read_bytes(f,b.payload+8,static_cast<std::size_t>(static_cast<std::uint64_t>(count)*stride),entries)){
      auto& offsets=track->mp4_samples->chunk_offsets;offsets.reserve(count);
      for(std::uint32_t i=0;i<count;++i)offsets.push_back(stride==8?u64(entries.data()+static_cast<std::size_t>(i)*8U):u32(entries.data()+static_cast<std::size_t>(i)*4U));
     }
    }
   }
  } else if(track&&track->mp4_samples&&b.type=="stsc"&&payload_size>=8){
   std::vector<std::uint8_t> h;if(read_bytes(f,b.payload,8,h)){
    const auto count=u32(h.data()+4);const auto bytes=static_cast<std::uint64_t>(count)*12U;
    if(count<=1000000U&&bytes<=payload_size-8U){
     std::vector<std::uint8_t> entries;if(read_bytes(f,b.payload+8,static_cast<std::size_t>(bytes),entries)){
      auto& rows=track->mp4_samples->sample_to_chunk;rows.reserve(count);
      for(std::uint32_t i=0;i<count;++i){const auto* q=entries.data()+static_cast<std::size_t>(i)*12U;rows.push_back({u32(q),u32(q+4),u32(q+8)});}
     }
    }
   }
  } else if(track&&track->mp4_samples&&b.type=="stts"&&payload_size>=8){
   std::vector<std::uint8_t> h;if(read_bytes(f,b.payload,8,h)){
    const auto count=u32(h.data()+4);const auto bytes=static_cast<std::uint64_t>(count)*8U;
    if(count<=1000000U&&bytes<=payload_size-8U){
     std::vector<std::uint8_t> entries;if(read_bytes(f,b.payload+8,static_cast<std::size_t>(bytes),entries)){
      auto& rows=track->mp4_samples->decode_time_runs;rows.reserve(count);
      for(std::uint32_t i=0;i<count;++i){const auto* q=entries.data()+static_cast<std::size_t>(i)*8U;rows.push_back({u32(q),u32(q+4)});}
     }
    }
   }
  } else if(track&&track->mp4_samples&&b.type=="ctts"&&payload_size>=8){
   std::vector<std::uint8_t> h;if(read_bytes(f,b.payload,8,h)){
    const auto count=u32(h.data()+4);const auto bytes=static_cast<std::uint64_t>(count)*8U;const bool signed_offsets=h[0]==1;
    if(count<=1000000U&&bytes<=payload_size-8U){
     std::vector<std::uint8_t> entries;if(read_bytes(f,b.payload+8,static_cast<std::size_t>(bytes),entries)){
      auto& rows=track->mp4_samples->composition_time_runs;rows.reserve(count);
      for(std::uint32_t i=0;i<count;++i){const auto* q=entries.data()+static_cast<std::size_t>(i)*8U;const auto raw=u32(q+4);const auto offset=signed_offsets?static_cast<std::int64_t>(std::bit_cast<std::int32_t>(raw)):static_cast<std::int64_t>(raw);rows.push_back({u32(q),offset});}
     }
    }
   }
  } else if(track&&track->mp4_samples&&b.type=="stss"&&payload_size>=8){
   std::vector<std::uint8_t> h;if(read_bytes(f,b.payload,8,h)){
    const auto count=u32(h.data()+4);const auto bytes=static_cast<std::uint64_t>(count)*4U;auto& t=*track->mp4_samples;t.has_sync_table=true;
    if(count<=10000000U&&bytes<=payload_size-8U){
     std::vector<std::uint8_t> entries;if(read_bytes(f,b.payload+8,static_cast<std::size_t>(bytes),entries)){
      t.sync_samples.reserve(count);for(std::uint32_t i=0;i<count;++i)t.sync_samples.push_back(u32(entries.data()+static_cast<std::size_t>(i)*4U));
     }
    }
   }
  } else if(track&&b.type=="stsd"&&payload_size>=16){
   std::vector<std::uint8_t> h;if(read_bytes(f,b.payload+8,8,h)){
    const auto entry_size=u32(h.data());track->codec.assign(reinterpret_cast<const char*>(h.data()+4),4);
    if(entry_size>=8&&entry_size<=payload_size-8){
     const auto entry_payload=b.payload+16U;
     const auto entry_end=b.payload+8U+entry_size;
     std::vector<std::uint8_t> e;
     if(read_bytes(f,b.payload+8,static_cast<std::size_t>(std::min<std::uint64_t>(entry_size,128)),e)&&e.size()>=36){
      if(track->kind==TrackKind::video){track->width=(std::uint32_t(e[32])<<8U)|e[33];track->height=(std::uint32_t(e[34])<<8U)|e[35];}
      if(track->kind==TrackKind::audio){
       track->channels=(std::uint32_t(e[24])<<8U)|e[25];
       track->bits_per_sample=(std::uint32_t(e[26])<<8U)|e[27];
       const auto rate_fixed=u32(e.data()+32);track->sample_rate=static_cast<double>(rate_fixed)/65536.0;
      }
     }
     parse_mp4_sample_entry_config(f,entry_payload,entry_end,*track);
    }
   }
  }
  p=b.end;
 }
}
bool vint(const FileReader& f,std::uint64_t& p,std::uint64_t& value,std::size_t& len,bool keep){
 std::uint8_t first{};if(p>=f.size()||!f.read_at(p,std::span<std::uint8_t>(&first,1))||first==0)return false;
 std::uint8_t mask=0x80;len=1;while((first&mask)==0&&len<=8){mask>>=1U;++len;}if(len>8||len>f.size()-p)return false;
 std::vector<std::uint8_t> v;if(!read_bytes(f,p,len,v))return false;
 value=keep?v[0]:std::uint64_t(v[0]&static_cast<std::uint8_t>(mask-1U));for(std::size_t i=1;i<len;++i)value=(value<<8U)|v[i];p+=len;return true;
}
bool master(std::uint64_t id){switch(id){case 0x18538067:case 0x1549A966:case 0x1654AE6B:case 0xAE:case 0xE0:case 0xE1:return true;default:return false;}}
double float_value(const std::vector<std::uint8_t>& b){
 if(b.size()==4){const auto bits=u32(b.data());return static_cast<double>(std::bit_cast<float>(bits));}
 if(b.size()==8){const auto bits=u64(b.data());return std::bit_cast<double>(bits);}return 0.0;
}
void parse_mkv_level(const FileReader& f,std::uint64_t begin,std::uint64_t end,MediaInfo& out,TrackInfo* track,unsigned depth,std::uint64_t timecode_scale=1000000ULL){
 if(depth>8)return;
 for(auto p=begin;p<end;){
  const auto start=p;std::uint64_t id=0,n=0;std::size_t il=0,nl=0;
  if(!vint(f,p,id,il,true)||!vint(f,p,n,nl,false))return;
  const auto unknown=(std::uint64_t{1}<<(7U*nl))-1U;
  if(n==unknown){if(id==0x18538067)n=end-p;else return;}
  if(n>end-p)return;
  const auto data=p,child_end=p+n;
  if(id==0xAE){out.tracks.emplace_back();parse_mkv_level(f,data,child_end,out,&out.tracks.back(),depth+1);}
  else if(master(id))parse_mkv_level(f,data,child_end,out,track,depth+1,timecode_scale);
  else {
   const auto sz=static_cast<std::size_t>(std::min<std::uint64_t>(n,256));std::vector<std::uint8_t> v;
   if(read_bytes(f,data,sz,v)){
    std::uint64_t num=0;if(!v.empty()&&v.size()<=8)for(auto x:v)num=(num<<8U)|x;
    if(track){
     switch(id){
      case 0xD7:track->number=num;break;
      case 0x83:track->kind=num==1?TrackKind::video:num==2?TrackKind::audio:num==17?TrackKind::subtitles:TrackKind::other;break;
      case 0x86:track->codec=text(v);break;
      case 0x63A2:if(n<=1024U*1024U&&n<=std::numeric_limits<std::size_t>::max())read_bytes(f,data,static_cast<std::size_t>(n),track->codec_private_data);break;
      case 0x22B59C:case 0x22B59D:track->language=text(v);break;
      case 0x23E383:track->default_duration_ns=num;break;
      case 0xB0:track->width=static_cast<std::uint32_t>(num);break;
      case 0xBA:track->height=static_cast<std::uint32_t>(num);break;
      case 0x9F:track->channels=static_cast<std::uint32_t>(num);break;
      case 0x6264:track->bits_per_sample=static_cast<std::uint32_t>(num);break;
      case 0xB5:track->sample_rate=float_value(v);break;
      case 0x88:track->is_default=num!=0;break;
      default:break;
     }
    } else if(id==0x2AD7B1&&v.size()<=8&&!v.empty()) {
     timecode_scale=num;out.matroska_timecode_scale_ns=num;
    } else if(id==0x4489){
     const auto d=float_value(v);
     if(std::isfinite(d)&&d>0)out.duration_ms=static_cast<std::uint64_t>((d*static_cast<double>(timecode_scale))/1000000.0);
    }
   }
  }
  p=child_end;if(p<=start)return;
 }
}
}
std::optional<MediaInfo> inspect_media(const FileReader& f){
 if(f.size()>=8){std::vector<std::uint8_t> h;if(read_bytes(f,0,8,h)&&std::string(reinterpret_cast<const char*>(h.data()+4),4)=="ftyp"){
  MediaInfo m;m.container="MP4 / ISO-BMFF";m.file_size=f.size();parse_mp4_children(f,0,f.size(),m,nullptr,0);
  m.tracks.erase(std::remove_if(m.tracks.begin(),m.tracks.end(),[](const auto&t){return t.number==0&&t.codec.empty()&&t.kind==TrackKind::other;}),m.tracks.end());
  for(auto& t:m.tracks){apply_aac_track_config(t);m.duration_ms=std::max(m.duration_ms,t.duration_ms);}
  return m;
 }}
 if(f.size()>=4){std::array<std::uint8_t,4>s{};if(f.read_at(0,s)&&s==std::array<std::uint8_t,4>{0x1A,0x45,0xDF,0xA3}){
  MediaInfo m;m.container="Matroska / EBML";m.file_size=f.size();parse_mkv_level(f,0,f.size(),m,nullptr,0,1000000ULL);for(auto& t:m.tracks)apply_aac_track_config(t);return m;
 }}
 return std::nullopt;
}
}
