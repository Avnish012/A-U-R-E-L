#include "aurel/container/inspector.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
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
 if(p>f.size()||n>f.size()-p)return false;\n b.resize(n);return f.read_at(p,b);
}
struct Box {std::uint64_t start{},payload{},end{};std::string type;};
bool box_at(const FileReader& f,std::uint64_t p,std::uint64_t parent_end,Box& b){
 if(p>parent_end||parent_end-p<8)return false;\n std::vector<std::uint8_t> h;
 if(!read_bytes(f,p,8,h))return false;\n std::uint64_t n=u32(h.data());std::uint64_t head=8;
 b.type.assign(reinterpret_cast<const char*>(h.data()+4),4);
 if(n==1){if(parent_end-p<16||!read_bytes(f,p,16,h))return false;n=u64(h.data()+8);head=16;}
 else if(n==0)n=parent_end-p;
 if(n<head||n>parent_end-p)return false;\n b.start=p;b.payload=p+head;b.end=p+n;return true;
}
void parse_mp4_children(const FileReader& f,std::uint64_t begin,std::uint64_t end,MediaInfo& out,TrackInfo* track,unsigned depth){
 if(depth>8)return;
 for(auto p=begin;p<=end&&end-p>=8;){
  Box b;if(!box_at(f,p,end,b))return;
  const auto payload_size=b.end-b.payload;
  if(b.type=="trak"){out.tracks.emplace_back();parse_mp4_children(f,b.payload,b.end,out,&out.tracks.back(),depth+1);}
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
     if(ts&&d!=std::numeric_limits<std::uint64_t>::max())track->duration_ms=static_cast<std::uint64_t>((static_cast<long double>(d)*1000.0L)/ts);
     track->language=lang15(static_cast<std::uint16_t>(((v[lang_off]<<8U)|v[lang_off+1])&0x7FFFU));
    }
   }
  } else if(track&&b.type=="stsd"&&payload_size>=16){
   std::vector<std::uint8_t> h;if(read_bytes(f,b.payload+8,8,h)){
    const auto entry_size=u32(h.data());track->codec.assign(reinterpret_cast<const char*>(h.data()+4),4);
    if(entry_size>=8&&entry_size<=payload_size-8){
     std::vector<std::uint8_t> e;if(read_bytes(f,b.payload+8,static_cast<std::size_t>(std::min<std::uint64_t>(entry_size,64)),e)&&e.size()>=36){
      if(track->kind==TrackKind::video){track->width=(std::uint32_t(e[32])<<8U)|e[33];track->height=(std::uint32_t(e[34])<<8U)|e[35];}
      if(track->kind==TrackKind::audio&&e.size()>=36){
       track->channels=(std::uint32_t(e[24])<<8U)|e[25];
       const auto rate_fixed=u32(e.data()+32);track->sample_rate=static_cast<double>(rate_fixed)/65536.0;
      }
     }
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
  if(n>end-p)return;\n  const auto data=p,child_end=p+n;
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
      case 0x22B59C:case 0x22B59D:track->language=text(v);break;
      case 0x23E383:track->duration_ms=num/1000000ULL;break;
      case 0xB0:track->width=static_cast<std::uint32_t>(num);break;
      case 0xBA:track->height=static_cast<std::uint32_t>(num);break;
      case 0x9F:track->channels=static_cast<std::uint32_t>(num);break;
      case 0xB5:track->sample_rate=float_value(v);break;
      case 0x88:track->is_default=num!=0;break;
      default:break;
     }
    } else if(id==0x2AD7B1&&v.size()<=8&&!v.empty()) {
     timecode_scale=num;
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
  for(const auto&t:m.tracks)m.duration_ms=std::max(m.duration_ms,t.duration_ms);\n  return m;
 }}
 if(f.size()>=4){std::array<std::uint8_t,4>s{};if(f.read_at(0,s)&&s==std::array<std::uint8_t,4>{0x1A,0x45,0xDF,0xA3}){
  MediaInfo m;m.container="Matroska / EBML";m.file_size=f.size();parse_mkv_level(f,0,f.size(),m,nullptr,0,1000000ULL);return m;
 }}
 return std::nullopt;
}
}
