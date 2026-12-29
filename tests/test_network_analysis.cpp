#include "icarus/network_analysis.hpp"
#include "icarus/report.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void check(bool condition, const std::string& message, int& failures) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << message << '\n';
    }
}

icarus::Scenario make_scenario() {
    icarus::Scenario scenario;
    scenario.name = "topology-test";
    scenario.zones = {{"A", "A"}, {"B", "B"}, {"C", "C"}, {"D", "D"}, {"E", "E"}};
    scenario.roads = {
        {"AB", "A", "B"},
        {"BC", "B", "C"},
        {"CA", "C", "A"},
        {"CD", "C", "D"}
    };
    return scenario;
}

}  // namespace

int main() {
    int failures = 0;
    const auto scenario = make_scenario();
    const auto metrics = icarus::analyze_network_topology(scenario);

    check(metrics.zone_count == 5, "counts all zones", failures);
    check(metrics.road_count == 4, "counts all directed roads", failures);
    check(metrics.weakly_connected_components == 2, "finds weak components", failures);
    check(metrics.largest_weak_component_zones == 4, "finds largest weak component", failures);
    check(metrics.strongly_connected_components == 3, "respects directed reachability for SCCs", failures);
    check(metrics.largest_strong_component_zones == 3, "finds largest strongly connected component", failures);
    check(metrics.isolated_zones == 1, "counts isolated zones", failures);
    check(metrics.articulation_zone_count == 1, "detects articulation zone", failures);
    check(metrics.articulation_zone_ids == std::vector<std::string>{"C"}, "returns articulation zone ID", failures);
    check(metrics.bridge_road_count == 1, "detects bridge road", failures);
    check(metrics.bridge_road_ids == std::vector<std::string>{"CD"}, "returns bridge road ID", failures);

    // Parallel road records must not be mistaken for a bridge pair.
    icarus::Scenario parallel;
    parallel.zones = {{"A", "A"}, {"B", "B"}};
    parallel.roads = {{"AB-1", "A", "B"}, {"AB-2", "A", "B"}};
    const auto parallel_metrics = icarus::analyze_network_topology(parallel);
    check(parallel_metrics.bridge_road_count == 0, "handles parallel roads without false bridges", failures);
    check(parallel_metrics.articulation_zone_count == 0, "does not report articulation in a two-zone multigraph", failures);
    check(parallel_metrics.strongly_connected_components == 2, "does not treat parallel one-way roads as bidirectional", failures);

    icarus::Scenario empty;
    const auto empty_metrics = icarus::analyze_network_topology(empty);
    check(empty_metrics.weakly_connected_components == 0, "handles an empty graph", failures);
    check(empty_metrics.strongly_connected_components == 0, "handles empty SCC analysis", failures);

    icarus::Scenario invalid;
    invalid.zones = {{"A", "A"}, {"A", "duplicate"}};
    bool rejected = false;
    try {
        (void)icarus::analyze_network_topology(invalid);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    check(rejected, "rejects duplicate zone identifiers", failures);

    invalid.zones = {{"A", "A"}, {"B", "B"}};
    invalid.roads = {{"BAD", "A", "UNKNOWN"}};
    rejected = false;
    try {
        (void)icarus::analyze_network_topology(invalid);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    check(rejected, "rejects unknown road endpoints", failures);

    // Long chains exercise iterative graph traversal without recursive stack use.
    icarus::Scenario long_chain;
    constexpr std::size_t chain_size = 20000;
    long_chain.zones.reserve(chain_size);
    long_chain.roads.reserve(chain_size - 1);
    for (std::size_t i = 0; i < chain_size; ++i) {
        const auto id = "Z" + std::to_string(i);
        long_chain.zones.push_back({id, id});
        if (i != 0) {
            long_chain.roads.push_back({"R" + std::to_string(i - 1),
                                        "Z" + std::to_string(i - 1), id});
        }
    }
    const auto chain_metrics = icarus::analyze_network_topology(long_chain);
    check(chain_metrics.weakly_connected_components == 1, "handles long connected chains", failures);
    check(chain_metrics.bridge_road_count == chain_size - 1, "finds bridges throughout long chains", failures);
    check(chain_metrics.articulation_zone_count == chain_size - 2, "finds articulation zones throughout long chains", failures);
    check(chain_metrics.strongly_connected_components == chain_size, "finds directed singleton SCCs in a long one-way chain", failures);

    const auto json = icarus::to_json(scenario, {});
    check(json.find("\"network_topology\"") != std::string::npos, "embeds topology analysis in JSON reports", failures);
    check(json.find("\"bridge_road_ids\": [\"CD\"]") != std::string::npos, "serializes bridge road identifiers", failures);

    if (failures != 0) {
        return 1;
    }
    std::cout << "All ICARUS network topology tests passed.\n";
    return 0;
}
