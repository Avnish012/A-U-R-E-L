#pragma once
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <span>
namespace aurel::io {
class FileReader {
public:
 explicit FileReader(const std::filesystem::path& path);
 [[nodiscard]] std::uint64_t size() const noexcept { return size_; }
 [[nodiscard]] bool read_at(std::uint64_t offset, std::span<std::uint8_t> destination) const;
private:
 mutable std::ifstream stream_;
 mutable std::mutex stream_mutex_;
 std::uint64_t size_{};
};
}
