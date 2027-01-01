#pragma once
#include "aurel/container/matroska_cluster.hpp"
#include <functional>
#include <optional>
#include <vector>
namespace aurel::container {
// Visits one parsed Cluster at a time. Returning false from the visitor stops the scan.
[[nodiscard]] bool visit_matroska_clusters(const aurel::io::FileReader& file,const std::function<bool(const MatroskaClusterInfo&)>& visitor);
[[nodiscard]] std::optional<std::vector<MatroskaClusterInfo>> scan_matroska_clusters(const aurel::io::FileReader& file);
}
