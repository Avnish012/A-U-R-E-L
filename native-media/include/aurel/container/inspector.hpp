#pragma once
#include "aurel/container/media_info.hpp"
#include "aurel/io/file_reader.hpp"
#include <optional>
namespace aurel::container {
[[nodiscard]] std::optional<MediaInfo> inspect_media(const aurel::io::FileReader& file);
}
