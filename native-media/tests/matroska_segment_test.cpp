#include "aurel/container/matroska_segment.hpp"
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

bool write_file(const std::filesystem::path& p,const std::vector<std::uint8_t>& data){
 std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),static_cast<std::streamsize>(data.size()));return f.good();
}
int main(){
 const auto path=std::filesystem::temp_directory_path()/"aurel-matroska-segment-test.mkv";int failed=0;
 try{
  std::vector<std::uint8_t> file{0x1A,0x45,0xDF,0xA3,0x80};
  file.insert(file.end(),{0x18,0x53,0x80,0x67,0xFF}); // unknown-size Segment
  file.insert(file.end(),{0x1F,0x43,0xB6,0x75,0xFF}); // unknown-size Cluster
  file.insert(file.end(),{0xE7,0x82,0x03,0xE8}); // Timecode 1000
  file.insert(file.end(),{0xA3,0x87,0x81,0x00,0x05,0x80,0xAA,0xBB,0xCC}); // SimpleBlock
  file.insert(file.end(),{0x1C,0x53,0xBB,0x6B,0x80}); // Cues marks Cluster end
  if(!write_file(path,file))++failed;
  else{
   aurel::io::FileReader f(path);const auto clusters=aurel::container::scan_matroska_clusters(f);
   if(!clusters||clusters->size()!=1||clusters->front().timecode!=1000||clusters->front().packets.size()!=1||
      clusters->front().packets.front().timestamp!=1005||!clusters->front().packets.front().keyframe)++failed;
  }
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";++failed;}
 std::error_code ec;std::filesystem::remove(path,ec);
 if(failed){std::cerr<<"Matroska Segment scan tests failed: "<<failed<<"\n";return 1;}
 std::cout<<"Matroska unknown-size Segment and Cluster scan tests passed\n";return 0;
}
