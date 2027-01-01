#pragma once
#include "aurel/container/media_packet.hpp"
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <optional>
#include <utility>
namespace aurel::container {
// Thread-safe bounded queue. push() applies back-pressure instead of growing memory.
class MediaPacketQueue {
public:
 struct Stats { std::size_t packet_count{}; std::uint64_t queued_bytes{}; bool closed{}; };
 explicit MediaPacketQueue(std::size_t max_packets,std::uint64_t max_bytes)
  : max_packets_(max_packets),max_bytes_(max_bytes) {}
 MediaPacketQueue(const MediaPacketQueue&)=delete;
 MediaPacketQueue& operator=(const MediaPacketQueue&)=delete;
 [[nodiscard]] bool push(MediaPacket packet){
  const auto bytes=packet_bytes(packet);
  if(max_packets_==0||max_bytes_==0||bytes>max_bytes_)return false;
  std::unique_lock lock(mutex_);
  not_full_.wait(lock,[&]{return closed_||(queue_.size()<max_packets_&&queued_bytes_<=max_bytes_-bytes);});
  if(closed_)return false;
  queued_bytes_+=bytes;queue_.push_back(Entry{std::move(packet),bytes});
  not_empty_.notify_one();return true;
 }
 [[nodiscard]] std::optional<MediaPacket> pop(){
  std::unique_lock lock(mutex_);
  not_empty_.wait(lock,[&]{return closed_||!queue_.empty();});
  if(queue_.empty())return std::nullopt;
  Entry entry=std::move(queue_.front());queue_.pop_front();queued_bytes_-=entry.bytes;
  not_full_.notify_all();return std::move(entry.packet);
 }
 void close(){
  {std::lock_guard lock(mutex_);closed_=true;}
  not_empty_.notify_all();not_full_.notify_all();
 }
 void clear(){
  {std::lock_guard lock(mutex_);queue_.clear();queued_bytes_=0;}
  not_full_.notify_all();
 }
 [[nodiscard]] Stats stats() const {
  std::lock_guard lock(mutex_);return Stats{queue_.size(),queued_bytes_,closed_};
 }
private:
 struct Entry { MediaPacket packet; std::uint64_t bytes{}; };
 static std::uint64_t packet_bytes(const MediaPacket& packet){
  if(packet.size)return packet.size;
  std::uint64_t total=0;
  for(const auto& frame:packet.frames){
   if(frame.size>UINT64_MAX-total)return UINT64_MAX;
   total+=frame.size;
  }
  return total;
 }
 const std::size_t max_packets_;
 const std::uint64_t max_bytes_;
 mutable std::mutex mutex_;
 std::condition_variable not_empty_,not_full_;
 std::deque<Entry> queue_;
 std::uint64_t queued_bytes_{};
 bool closed_{};
};
}
