#include "icarus/network_analysis.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

namespace icarus {
namespace {

constexpr std::size_t no_index = std::numeric_limits<std::size_t>::max();

struct Arc {
    std::size_t target;
    std::size_t road_index;
};

struct DfsFrame {
    std::size_t vertex;
    std::size_t next_arc;
};

}  // namespace

NetworkTopologyMetrics analyze_network_topology(const Scenario& scenario) {
    NetworkTopologyMetrics metrics;
    metrics.zone_count = scenario.zones.size();
    metrics.road_count = scenario.roads.size();

    std::unordered_map<std::string, std::size_t> zone_index;
    zone_index.reserve(scenario.zones.size());
    for (std::size_t i = 0; i < scenario.zones.size(); ++i) {
        const auto& id = scenario.zones[i].id;
        if (id.empty() || !zone_index.emplace(id, i).second) {
            throw std::invalid_argument("network analysis requires non-empty, unique zone IDs");
        }
    }

    std::unordered_set<std::string> road_ids;
    road_ids.reserve(scenario.roads.size());
    std::vector<std::vector<Arc>> undirected(scenario.zones.size());
    std::vector<std::vector<std::size_t>> directed(scenario.zones.size());
    std::vector<std::vector<std::size_t>> reversed(scenario.zones.size());

    for (std::size_t i = 0; i < scenario.roads.size(); ++i) {
        const auto& road = scenario.roads[i];
        const auto from = zone_index.find(road.from_zone);
        const auto to = zone_index.find(road.to_zone);
        if (road.id.empty() || !road_ids.insert(road.id).second ||
            from == zone_index.end() || to == zone_index.end() || from->second == to->second) {
            throw std::invalid_argument("network analysis requires unique road IDs and valid, distinct endpoints");
        }

        undirected[from->second].push_back({to->second, i});
        undirected[to->second].push_back({from->second, i});
        directed[from->second].push_back(to->second);
        reversed[to->second].push_back(from->second);
    }

    // Weakly connected components and isolated zones use the undirected view.
    std::vector<bool> weak_visited(scenario.zones.size(), false);
    std::vector<std::size_t> pending;
    for (std::size_t root = 0; root < scenario.zones.size(); ++root) {
        if (undirected[root].empty()) {
            ++metrics.isolated_zones;
        }
        if (weak_visited[root]) {
            continue;
        }

        ++metrics.weakly_connected_components;
        std::size_t component_size = 0;
        pending.clear();
        pending.push_back(root);
        weak_visited[root] = true;
        while (!pending.empty()) {
            const auto vertex = pending.back();
            pending.pop_back();
            ++component_size;
            for (const auto& arc : undirected[vertex]) {
                if (!weak_visited[arc.target]) {
                    weak_visited[arc.target] = true;
                    pending.push_back(arc.target);
                }
            }
        }
        metrics.largest_weak_component_zones =
            std::max(metrics.largest_weak_component_zones, component_size);
    }

    // Iterative Tarjan traversal avoids call-stack exhaustion on long road chains.
    const auto zone_count = scenario.zones.size();
    std::vector<std::size_t> discovery(zone_count, no_index);
    std::vector<std::size_t> low(zone_count, no_index);
    std::vector<std::size_t> parent(zone_count, no_index);
    std::vector<std::size_t> parent_road(zone_count, no_index);
    std::vector<std::size_t> child_count(zone_count, 0);
    std::vector<bool> articulation(zone_count, false);
    std::vector<DfsFrame> frames;
    std::size_t clock = 0;

    for (std::size_t root = 0; root < zone_count; ++root) {
        if (discovery[root] != no_index) {
            continue;
        }
        discovery[root] = low[root] = clock++;
        frames.push_back({root, 0});

        while (!frames.empty()) {
            auto& frame = frames.back();
            const auto vertex = frame.vertex;
            if (frame.next_arc < undirected[vertex].size()) {
                const auto arc = undirected[vertex][frame.next_arc++];
                if (arc.road_index == parent_road[vertex]) {
                    continue;
                }
                if (discovery[arc.target] == no_index) {
                    parent[arc.target] = vertex;
                    parent_road[arc.target] = arc.road_index;
                    ++child_count[vertex];
                    discovery[arc.target] = low[arc.target] = clock++;
                    frames.push_back({arc.target, 0});
                } else {
                    low[vertex] = std::min(low[vertex], discovery[arc.target]);
                }
                continue;
            }

            frames.pop_back();
            const auto parent_vertex = parent[vertex];
            if (parent_vertex != no_index) {
                low[parent_vertex] = std::min(low[parent_vertex], low[vertex]);
                if (low[vertex] > discovery[parent_vertex]) {
                    metrics.bridge_road_ids.push_back(scenario.roads[parent_road[vertex]].id);
                }
                if (parent[parent_vertex] != no_index && low[vertex] >= discovery[parent_vertex]) {
                    articulation[parent_vertex] = true;
                }
            } else if (child_count[vertex] > 1) {
                articulation[vertex] = true;
            }
        }
    }

    for (std::size_t i = 0; i < articulation.size(); ++i) {
        if (articulation[i]) {
            metrics.articulation_zone_ids.push_back(scenario.zones[i].id);
        }
    }
    std::sort(metrics.articulation_zone_ids.begin(), metrics.articulation_zone_ids.end());
    std::sort(metrics.bridge_road_ids.begin(), metrics.bridge_road_ids.end());
    metrics.articulation_zone_count = metrics.articulation_zone_ids.size();
    metrics.bridge_road_count = metrics.bridge_road_ids.size();

    // Iterative Kosaraju traversal computes strongly connected components.
    std::vector<bool> directed_visited(zone_count, false);
    std::vector<std::size_t> finish_order;
    finish_order.reserve(zone_count);
    std::vector<DfsFrame> directed_frames;
    for (std::size_t root = 0; root < zone_count; ++root) {
        if (directed_visited[root]) {
            continue;
        }
        directed_visited[root] = true;
        directed_frames.push_back({root, 0});
        while (!directed_frames.empty()) {
            auto& frame = directed_frames.back();
            if (frame.next_arc < directed[frame.vertex].size()) {
                const auto next = directed[frame.vertex][frame.next_arc++];
                if (!directed_visited[next]) {
                    directed_visited[next] = true;
                    directed_frames.push_back({next, 0});
                }
            } else {
                finish_order.push_back(frame.vertex);
                directed_frames.pop_back();
            }
        }
    }

    std::vector<bool> assigned(zone_count, false);
    for (auto it = finish_order.rbegin(); it != finish_order.rend(); ++it) {
        if (assigned[*it]) {
            continue;
        }
        ++metrics.strongly_connected_components;
        std::size_t component_size = 0;
        pending.clear();
        pending.push_back(*it);
        assigned[*it] = true;
        while (!pending.empty()) {
            const auto vertex = pending.back();
            pending.pop_back();
            ++component_size;
            for (const auto next : reversed[vertex]) {
                if (!assigned[next]) {
                    assigned[next] = true;
                    pending.push_back(next);
                }
            }
        }
        metrics.largest_strong_component_zones =
            std::max(metrics.largest_strong_component_zones, component_size);
    }

    return metrics;
}

}  // namespace icarus
