#pragma once

#include "icarus/model.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace icarus {

// Static graph diagnostics. Road direction is preserved for SCC metrics and
// deliberately ignored for weak-connectivity, bridge, and articulation tests.
struct NetworkTopologyMetrics {
    std::size_t zone_count = 0;
    std::size_t road_count = 0;
    std::size_t weakly_connected_components = 0;
    std::size_t strongly_connected_components = 0;
    std::size_t largest_weak_component_zones = 0;
    std::size_t largest_strong_component_zones = 0;
    std::size_t isolated_zones = 0;
    std::size_t articulation_zone_count = 0;
    std::size_t bridge_road_count = 0;
    std::vector<std::string> articulation_zone_ids;
    std::vector<std::string> bridge_road_ids;
};

// Throws std::invalid_argument for duplicate/empty IDs, unknown endpoints,
// or self-loop roads. Runs in O(V + E) time and memory.
NetworkTopologyMetrics analyze_network_topology(const Scenario& scenario);

}  // namespace icarus
