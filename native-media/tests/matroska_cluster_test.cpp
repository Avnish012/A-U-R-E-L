#include "aurel/container/matroska_cluster.hpp"
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
void element(std::vector<std::uint8_t>& out,std::uint8_t id,const std::vector<std::uint8_t>& payload){
 if(payload.size()>=127)throw std::runtime_error("test EBML element too large");
 out.push_back(id);out.push_back(static_cast<std::uint8_t>(0x80U|payload.size()));
 out.insert(out.end(),payload.begin(),payload.end());
}
bool write_file(const std::filesystem::path& p,const std::vector<std::uint8_t>& data){
 std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),static_cast<std::streamsize>(data.size()));return f.good();
}
}
int main(){
 const auto path=std::filesystem::temp_directory_path()/"aurel-matroska-cluster-test.bin";int failed=0;
 try{
  std::vector<std::uint8_t> cluster;
  element(cluster,0xE7,{0x03,0xE8}); // Cluster timecode 1000
  element(cluster,0xA3,{0x81,0x00,0x05,0x80,0xAA,0xBB,0xCC}); // SimpleBlock at +5
  std::vector<std::uint8_t> group;
  element(group,0xA1,{0x81,0xFF,0xFD,0x00,0xDD}); // Block at -3
  element(group,0xFB,{0xFF}); // ReferenceBlock: not a keyframe
  element(group,0x9B,{0x0A}); // BlockDuration 10 ticks
  element(cluster,0xA0,group);
  if(!write_file(path,cluster))++failed;
  else{
   aurel::io::FileReader f(path);const auto c=aurel::container::parse_matroska_cluster(f,0,cluster.size());
   if(!c||c->timecode!=1000||c->packets.size()!=2)++failed;
   else{
    const auto& simple=c->packets[0];const auto& grouped=c->packets[1];
    if(simple.timestamp!=1005||!simple.keyframe||!simple.from_simple_block||simple.block.frames.size()!=1||
       grouped.timestamp!=997||grouped.keyframe||grouped.from_simple_block||!grouped.duration||*grouped.duration!=10||
       grouped.block.frames.size()!=1||!aurel::container::normalize_matroska_cluster_timestamps(*c,1000000ULL))++failed;
    else if(c->packets[0].timestamp_ns!=1005000000LL||!c->packets[1].duration_ns||*c->packets[1].duration_ns!=10000000ULL)++failed;
   }
  }
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";++failed;}
 std::error_code ec;std::filesystem::remove(path,ec);
 if(failed){std::cerr<<"Matroska Cluster tests failed: "<<failed<<"\n";return 1;}
 std::cout<<"Matroska Cluster timestamp and BlockGroup tests passed\n";return 0;
}
