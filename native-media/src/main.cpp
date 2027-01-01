#include "aurel/container/inspector.hpp"
#include <iostream>
#include <string>
int main(int argc,char**argv){
 if(argc!=2){std::cerr<<"Usage: aurel-media-inspect <media-file>\n";return 2;}
 try{
  aurel::io::FileReader file(argv[1]);const auto info=aurel::container::inspect_media(file);
  if(!info){std::cerr<<"Unsupported container: MP4 or Matroska expected.\n";return 1;}
  std::cout<<"Container: "<<info->container<<"\nSize: "<<info->file_size<<" bytes\nDuration: "<<info->duration_ms<<" ms\nTracks: "<<info->tracks.size()<<"\n";
  for(std::size_t i=0;i<info->tracks.size();++i){const auto&t=info->tracks[i];
   const char* kind=t.kind==aurel::container::TrackKind::video?"video":t.kind==aurel::container::TrackKind::audio?"audio":t.kind==aurel::container::TrackKind::subtitles?"subtitles":"other";
   std::cout<<"  ["<<i<<"] #"<<t.number<<" "<<kind<<" codec="<<(t.codec.empty()?"unknown":t.codec)<<" language="<<t.language;
   if(t.width&&t.height)std::cout<<" "<<t.width<<"x"<<t.height;
   if(t.channels)std::cout<<" channels="<<t.channels;
   if(t.sample_rate>0)std::cout<<" sample_rate="<<t.sample_rate;
   if(t.is_default)std::cout<<" default";
   if(t.mp4_samples)std::cout<<" samples="<<t.mp4_samples->sample_count;
   std::cout<<"\n";
  }
  return 0;
 }catch(const std::exception&e){std::cerr<<"Inspection failed: "<<e.what()<<"\n";return 2;}
}
