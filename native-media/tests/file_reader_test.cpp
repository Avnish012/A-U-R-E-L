#include "aurel/io/file_reader.hpp"
#include <array>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
#include <vector>

int main() {
 const auto path=std::filesystem::temp_directory_path()/"aurel-file-reader-test.bin";
 {
  std::ofstream out(path,std::ios::binary);
  const std::array<std::uint8_t,6> bytes{10,20,30,40,50,60};
  out.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
 }
 std::atomic<int> failures{0};
 try {
  aurel::io::FileReader reader(path);
  if(reader.size()!=6) ++failures;
  std::array<std::uint8_t,3> middle{};
  if(!reader.read_at(2,middle)||middle!=std::array<std::uint8_t,3>{30,40,50}) ++failures;
  std::array<std::uint8_t,2> out_of_bounds{};
  if(reader.read_at(5,out_of_bounds)) ++failures;
  std::array<std::uint8_t,0> empty{};
  if(!reader.read_at(6,empty)) ++failures;
  std::vector<std::thread> workers;
  for(int i=0;i<8;++i)workers.emplace_back([&reader,&failures]{
   for(int n=0;n<100;++n){std::array<std::uint8_t,2> part{};if(!reader.read_at(2,part)||part!=std::array<std::uint8_t,2>{30,40})++failures;}
  });
  for(auto& worker:workers)worker.join();
 } catch(...) { ++failures; }
 std::error_code ec;std::filesystem::remove(path,ec);
 if(failures){std::cerr<<"FileReader tests failed: "<<failures<<"\n";return 1;}
 std::cout<<"FileReader bounded range tests passed\n";return 0;
}
