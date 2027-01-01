#pragma once
#include "aurel/container/matroska_cluster.hpp"
#include <optional>
#include <vector>

namespace aurel::container {
[[nodiscard]] std::optional<std::vector<MatroskaClusterInfo>> scan_matroska_clusters(
 const aurel::io::FileReader& file);
}
