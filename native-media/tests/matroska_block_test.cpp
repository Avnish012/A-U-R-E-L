#include "aurel/container/matroska_block.hpp"
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

namespace {
bool write_file(const std::filesystem::path& path,const std::vector<std::uint8_t>& bytes){
 std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));return out.good();
}
}
int main(){
 const auto path=std::filesystem::temp_directory_path()/"aurel-matroska-block-test.bin";
 int failed=0;
 try{
  // One keyframe with no lacing.
  const std::vector<std::uint8_t> simple{0x81,0x00,0x0A,0x80,0xAA,0xBB,0xCC};
  if(!write_file(path,simple))++failed;
  else{
   aurel::io::FileReader f(path);const auto b=aurel::container::parse_matroska_block(f,0,simple.size());
   if(!b||b->track_number!=1||b->relative_timecode!=10||!b->keyframe_flag||
      b->lacing!=aurel::container::MatroskaLacing::none||b->frames.size()!=1||
      b->frames[0].offset!=4||b->frames[0].size!=3)++failed;
  }
  // Xiph lacing: two frames, first size 2 and final size 3.
  const std::vector<std::uint8_t> xiph{0x81,0x00,0x00,0x82,0x01,0x02,1,2,3,4,5};
  if(!write_file(path,xiph))++failed;
  else{
   aurel::io::FileReader f(path);const auto b=aurel::container::parse_matroska_block(f,0,xiph.size());
   if(!b||b->lacing!=aurel::container::MatroskaLacing::xiph||b->frames.size()!=2||
      b->frames[0].offset!=6||b->frames[0].size!=2||b->frames[1].offset!=8||b->frames[1].size!=3)++failed;
  }
  // Fixed lacing: two equal frames.
  const std::vector<std::uint8_t> fixed{0x81,0x00,0x00,0x84,0x01,1,2,3,4};
  if(!write_file(path,fixed))++failed;
  else{
   aurel::io::FileReader f(path);const auto b=aurel::container::parse_matroska_block(f,0,fixed.size());
   if(!b||b->lacing!=aurel::container::MatroskaLacing::fixed||b->frames.size()!=2||
      b->frames[0].size!=2||b->frames[1].size!=2)++failed;
  }
  // EBML lacing: sizes 2, then +1, then the remaining 4 bytes.
  const std::vector<std::uint8_t> ebml{0x81,0x00,0x00,0x86,0x02,0x82,0xC0,1,2,3,4,5,6,7,8,9};
  if(!write_file(path,ebml))++failed;
  else{
   aurel::io::FileReader f(path);const auto b=aurel::container::parse_matroska_block(f,0,ebml.size());
   if(!b||b->lacing!=aurel::container::MatroskaLacing::ebml||b->frames.size()!=3||
      b->frames[0].size!=2||b->frames[1].size!=3||b->frames[2].size!=4)++failed;
  }
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";++failed;}
 std::error_code ec;std::filesystem::remove(path,ec);
 if(failed){std::cerr<<"Matroska block tests failed: "<<failed<<"\n";return 1;}
 std::cout<<"Matroska block and lacing tests passed\n";return 0;
}
