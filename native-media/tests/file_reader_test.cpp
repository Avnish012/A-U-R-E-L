#include "aurel/io/file_reader.hpp"
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>

int main() {
 const auto path=std::filesystem::temp_directory_path()/"aurel-file-reader-test.bin";
 {
  std::ofstream out(path,std::ios::binary);
  const std::array<std::uint8_t,6> bytes{10,20,30,40,50,60};
  out.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
 }
 int failures=0;
 try {
  aurel::io::FileReader reader(path);
  if(reader.size()!=6) ++failures;
  std::array<std::uint8_t,3> middle{};
  if(!reader.read_at(2,middle)||middle!=std::array<std::uint8_t,3>{30,40,50}) ++failures;
  std::array<std::uint8_t,2> out_of_bounds{};
  if(reader.read_at(5,out_of_bounds)) ++failures;
  std::array<std::uint8_t,0> empty{};
  if(!reader.read_at(6,empty)) ++failures;
 } catch(...) { ++failures; }
 std::error_code ec;std::filesystem::remove(path,ec);
 if(failures){std::cerr<<"FileReader tests failed: "<<failures<<"\n";return 1;}
 std::cout<<"FileReader bounded range tests passed\n";return 0;
}
