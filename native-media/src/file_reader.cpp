#include "aurel/io/file_reader.hpp"
#include <limits>
#include <stdexcept>
#include <mutex>
namespace aurel::io {
FileReader::FileReader(const std::filesystem::path& path):stream_(path,std::ios::binary){
 if(!stream_)throw std::runtime_error("Cannot open media file.");
 stream_.seekg(0,std::ios::end);const auto end=stream_.tellg();
 if(end<0)throw std::runtime_error("Cannot determine media file size.");
 size_=static_cast<std::uint64_t>(end);stream_.seekg(0,std::ios::beg);
}
bool FileReader::read_at(std::uint64_t offset,std::span<std::uint8_t> out)const{
 std::lock_guard<std::mutex> lock(stream_mutex_);
 if(offset>size_||out.size()>size_-offset)return false;
 if(out.empty())return true;
 if(offset>static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max())||
 out.size()>static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max()))return false;
 stream_.clear();stream_.seekg(static_cast<std::streamoff>(offset),std::ios::beg);if(!stream_)return false;
 stream_.read(reinterpret_cast<char*>(out.data()),static_cast<std::streamsize>(out.size()));
 return stream_.good()||stream_.gcount()==static_cast<std::streamsize>(out.size());
}
}
