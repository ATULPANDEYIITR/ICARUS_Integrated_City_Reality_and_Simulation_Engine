#include "icarus/simulation.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace icarus {
namespace {

constexpr double epsilon = 1e-9;

// A deterministic hourly demand profile; the simulation does not use random state.
double demand_multiplier(int hour) {
    if (hour >= 7 && hour <= 9) {
        return 1.35;
    }
    if (hour >= 16 && hour <= 18) {
        return 1.45;
    }
    if (hour <= 5) {
        return 0.65;
    }
    if (hour >= 22) {
        return 0.80;
    }
    return 0.95;
}

}  // namespace

std::vector<StepMetrics> simulate(const Scenario& scenario, const SimulationConfig& config) {
    if (config.steps == 0 || config.steps > 10000) {
        throw std::invalid_argument("steps must be between 1 and 10,000");
    }
    if (config.start_hour < 0 || config.start_hour > 23) {
        throw std::invalid_argument("start_hour must be between 0 and 23");
    }
    if (scenario.zones.empty() || scenario.roads.empty()) {
        throw std::invalid_argument("scenario must contain at least one zone and one road");
    }

    long long total_population = 0;
    long double covered_population = 0.0L;
    long double risk_weighted_covered_population = 0.0L;
    long double risk_weighted_population = 0.0L;
    for (const auto& zone : scenario.zones) {
        total_population += zone.population;
        const auto covered = std::min(zone.population, zone.service_capacity);
        const long double weight = static_cast<long double>(zone.population) * (1.0L + zone.baseline_risk);
        covered_population += static_cast<long double>(covered);
        risk_weighted_covered_population += weight *
            (zone.population == 0 ? 1.0L : static_cast<long double>(covered) / zone.population);
        risk_weighted_population += weight;
    }
    const double service_coverage = total_population == 0
        ? 1.0
        : static_cast<double>(covered_population / static_cast<long double>(total_population));
    const double risk_weighted_coverage = risk_weighted_population <= 0.0L
        ? 1.0
        : static_cast<double>(risk_weighted_covered_population / risk_weighted_population);

    std::vector<StepMetrics> results;
    results.reserve(config.steps);
    for (std::size_t step = 0; step < config.steps; ++step) {
        StepMetrics metrics;
        metrics.step = step;
        metrics.hour = (config.start_hour + static_cast<int>(step % 24)) % 24;
        metrics.population = total_population;
        metrics.service_coverage = service_coverage;
        metrics.risk_weighted_service_coverage = risk_weighted_coverage;
        metrics.roads.reserve(scenario.roads.size());

        long double weighted_travel_time = 0.0L;
        long double total_demand = 0.0L;
        long double unserved_demand = 0.0L;
        for (const auto& road : scenario.roads) {
            double capacity_factor = 1.0;
            for (const auto& disruption : scenario.disruptions) {
                if (disruption.road_id == road.id && step >= disruption.start_step && step < disruption.end_step) {
                    capacity_factor *= disruption.capacity_factor;
                }
            }

            RoadMetrics road_metrics;
            road_metrics.id = road.id;
            road_metrics.from_zone = road.from_zone;
            road_metrics.to_zone = road.to_zone;
            road_metrics.demand_vehicles = road.baseline_demand * demand_multiplier(metrics.hour);
            road_metrics.effective_capacity_vehicles = road.capacity_vehicles * capacity_factor;
            total_demand += road_metrics.demand_vehicles;

            if (road_metrics.effective_capacity_vehicles <= epsilon) {
                road_metrics.closed = true;
                road_metrics.utilization = 0.0;
                road_metrics.travel_time_minutes = road.free_flow_minutes * 5.0;
                unserved_demand += road_metrics.demand_vehicles;
                ++metrics.closed_roads;
            } else {
                road_metrics.utilization = road_metrics.demand_vehicles / road_metrics.effective_capacity_vehicles;
                if (road_metrics.utilization > 1.0) {
                    ++metrics.congested_roads;
                }
                const double bounded_utilization = std::min(road_metrics.utilization, 10.0);
                const double utilization_squared = bounded_utilization * bounded_utilization;
                const double utilization_fourth = utilization_squared * utilization_squared;
                road_metrics.travel_time_minutes = road.free_flow_minutes *
                    (1.0 + 0.15 * utilization_fourth);
            }
            weighted_travel_time += static_cast<long double>(road_metrics.demand_vehicles) *
                                    road_metrics.travel_time_minutes;
            metrics.roads.push_back(std::move(road_metrics));
        }
        metrics.total_demand_vehicles = static_cast<double>(total_demand);
        metrics.unserved_demand_vehicles = static_cast<double>(unserved_demand);
        metrics.demand_weighted_travel_time_minutes = total_demand <= 0.0L
            ? 0.0
            : static_cast<double>(weighted_travel_time / total_demand);
        results.push_back(std::move(metrics));
    }
    return results;
}

}  // namespace icarus
