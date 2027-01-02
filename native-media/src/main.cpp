#include "aurel/container/inspector.hpp"
#include <iostream>
#include <string>
#include <string_view>

namespace {
std::string json_string(std::string_view value) {
 std::string out="\"";
 constexpr char hex[]="0123456789abcdef";
 for (const unsigned char c : value) {
  switch(c) {
   case '"': out+="\\\""; break;
   case '\\': out+="\\\\"; break;
   case '\b': out+="\\b"; break;
   case '\f': out+="\\f"; break;
   case '\n': out+="\\n"; break;
   case '\r': out+="\\r"; break;
   case '\t': out+="\\t"; break;
   default:
    if(c<0x20U){out+="\\u00";out.push_back(hex[c>>4U]);out.push_back(hex[c&0x0FU]);}
    else out.push_back(static_cast<char>(c));
  }
 }
 out.push_back('"');return out;
}
const char* kind_name(aurel::container::TrackKind kind) {
 switch(kind) {
  case aurel::container::TrackKind::video:return "video";
  case aurel::container::TrackKind::audio:return "audio";
  case aurel::container::TrackKind::subtitles:return "subtitles";
  default:return "other";
 }
}
void print_json(const aurel::container::MediaInfo& info) {
 std::cout<<"{\"available\":true,\"engine\":\"AUREL Native Media Engine\","
          <<"\"container\":"<<json_string(info.container)<<","
          <<"\"fileSize\":"<<info.file_size<<","
          <<"\"durationMs\":"<<info.duration_ms<<","
          <<"\"tracks\":[";
 for(std::size_t i=0;i<info.tracks.size();++i) {
  const auto& t=info.tracks[i];if(i)std::cout<<',';
  std::cout<<"{\"index\":"<<i<<",\"id\":"<<t.number
           <<",\"kind\":"<<json_string(kind_name(t.kind))
           <<",\"codec\":"<<json_string(t.codec)
           <<",\"codecProfile\":"<<json_string(t.codec_profile)
           <<",\"language\":"<<json_string(t.language)
           <<",\"title\":"<<json_string(t.name)
           <<",\"durationMs\":"<<t.duration_ms
           <<",\"width\":"<<t.width<<",\"height\":"<<t.height
           <<",\"channels\":"<<t.channels<<",\"bitsPerSample\":"<<t.bits_per_sample
           <<",\"sampleRate\":"<<t.sample_rate
           <<",\"default\":"<<(t.is_default?"true":"false");
  if(t.mp4_samples)std::cout<<",\"sampleCount\":"<<t.mp4_samples->sample_count;
  std::cout<<'}';
 }
 std::cout<<"]}\n";
}
}
int main(int argc,char** argv) {
 bool as_json=false;const char* file_path=nullptr;
 if(argc==2)file_path=argv[1];
 else if(argc==3&&std::string_view(argv[1])=="--json"){as_json=true;file_path=argv[2];}
 else {std::cerr<<"Usage: aurel-media-inspect [--json] <media-file>\n";return 2;}
 try {
  aurel::io::FileReader file(file_path);const auto info=aurel::container::inspect_media(file);
  if(!info){if(as_json)std::cout<<"{\"available\":false,\"error\":\"Unsupported container; MP4 or Matroska expected.\"}\n";else std::cerr<<"Unsupported container: MP4 or Matroska expected.\n";return 1;}
  if(as_json){print_json(*info);return 0;}
  std::cout<<"Container: "<<info->container<<"\nSize: "<<info->file_size<<" bytes\nDuration: "<<info->duration_ms<<" ms\nTracks: "<<info->tracks.size()<<"\n";
  for(std::size_t i=0;i<info->tracks.size();++i){const auto& t=info->tracks[i];
   std::cout<<"  ["<<i<<"] #"<<t.number<<" "<<kind_name(t.kind)<<" codec="<<(t.codec.empty()?"unknown":t.codec)<<" language="<<t.language;
   if(t.width&&t.height)std::cout<<" "<<t.width<<"x"<<t.height;
   if(!t.codec_profile.empty())std::cout<<" profile="<<t.codec_profile;
   if(t.channels)std::cout<<" channels="<<t.channels;
   if(t.sample_rate>0)std::cout<<" sample_rate="<<t.sample_rate;
   if(t.is_default)std::cout<<" default";
   if(t.mp4_samples)std::cout<<" samples="<<t.mp4_samples->sample_count;
   std::cout<<"\n";
  }
  return 0;
 } catch(const std::exception& e) {
  if(as_json)std::cout<<"{\"available\":false,\"error\":"<<json_string(e.what())<<"}\n";
  else std::cerr<<"Inspection failed: "<<e.what()<<"\n";
  return 2;
 }
}
