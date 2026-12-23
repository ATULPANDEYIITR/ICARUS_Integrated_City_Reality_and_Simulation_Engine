#include "icarus/simulation.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <unordered_set>

namespace icarus {
namespace {

constexpr double epsilon = 1e-9;

void validate_scenario(const Scenario& scenario) {
    std::unordered_set<std::string> zone_ids;
    long long population_total = 0;
    for (const auto& zone : scenario.zones) {
        if (zone.id.empty() || zone.name.empty() || !zone_ids.insert(zone.id).second) {
            throw std::invalid_argument("scenario contains an empty or duplicate zone identifier/name");
        }
        if (zone.population < 0 || zone.population > 1000000000LL ||
            zone.service_capacity < 0 || zone.service_capacity > 1000000000LL ||
            !std::isfinite(zone.baseline_risk) || zone.baseline_risk < 0.0 || zone.baseline_risk > 1.0) {
            throw std::invalid_argument("scenario contains invalid zone population, service capacity, or risk");
        }
        if (population_total > std::numeric_limits<long long>::max() - zone.population) {
            throw std::invalid_argument("scenario population total exceeds the supported range");
        }
        population_total += zone.population;
    }

    std::unordered_set<std::string> road_ids;
    for (const auto& road : scenario.roads) {
        if (road.id.empty() || !road_ids.insert(road.id).second ||
            road.from_zone.empty() || road.to_zone.empty() ||
            zone_ids.count(road.from_zone) == 0 || zone_ids.count(road.to_zone) == 0 ||
            road.from_zone == road.to_zone) {
            throw std::invalid_argument("scenario contains a duplicate road or an invalid road-to-zone reference");
        }
        if (!std::isfinite(road.capacity_vehicles) || road.capacity_vehicles <= 0.0 ||
            road.capacity_vehicles > 1000000000.0 ||
            !std::isfinite(road.free_flow_minutes) || road.free_flow_minutes <= 0.0 ||
            road.free_flow_minutes > 1000000.0 ||
            !std::isfinite(road.baseline_demand) || road.baseline_demand < 0.0 ||
            road.baseline_demand > 1000000000.0) {
            throw std::invalid_argument("scenario contains invalid road capacity, travel time, or demand");
        }
    }

    std::unordered_set<std::string> event_ids;
    for (const auto& disruption : scenario.disruptions) {
        if (disruption.id.empty() || !event_ids.insert(disruption.id).second ||
            disruption.road_id.empty() || road_ids.count(disruption.road_id) == 0 ||
            disruption.end_step <= disruption.start_step) {
            throw std::invalid_argument("scenario contains a duplicate or invalid disruption reference/interval");
        }
        if (!std::isfinite(disruption.capacity_factor) ||
            disruption.capacity_factor < 0.0 || disruption.capacity_factor > 1.0) {
            throw std::invalid_argument("scenario contains an invalid disruption capacity factor");
        }
    }

    for (const double multiplier : scenario.hourly_demand_multipliers) {
        if (!std::isfinite(multiplier) || multiplier < 0.0 || multiplier > 10.0) {
            throw std::invalid_argument("hourly demand multipliers must be finite values between 0 and 10");
        }
    }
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
    validate_scenario(scenario);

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

    long double nominal_network_capacity = 0.0L;
    for (const auto& road : scenario.roads) {
        nominal_network_capacity += road.capacity_vehicles;
    }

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
        long double effective_network_capacity = 0.0L;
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
            road_metrics.demand_vehicles =
                road.baseline_demand * scenario.hourly_demand_multipliers[static_cast<std::size_t>(metrics.hour)];
            road_metrics.capacity_factor = capacity_factor;
            road_metrics.disrupted = capacity_factor < 1.0 - epsilon;
            road_metrics.effective_capacity_vehicles = road.capacity_vehicles * capacity_factor;
            total_demand += road_metrics.demand_vehicles;
            effective_network_capacity += road_metrics.effective_capacity_vehicles;

            if (road_metrics.disrupted) {
                ++metrics.disrupted_roads;
            }
            if (road_metrics.effective_capacity_vehicles <= epsilon) {
                road_metrics.closed = true;
                road_metrics.utilization = 0.0;
                road_metrics.travel_time_minutes = road.free_flow_minutes * 5.0;
                unserved_demand += road_metrics.demand_vehicles;
                ++metrics.closed_roads;
            } else {
                road_metrics.utilization = road_metrics.demand_vehicles / road_metrics.effective_capacity_vehicles;
                metrics.maximum_open_road_utilization =
                    std::max(metrics.maximum_open_road_utilization, road_metrics.utilization);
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
        metrics.unserved_demand_share = total_demand <= 0.0L
            ? 0.0
            : static_cast<double>(unserved_demand / total_demand);
        metrics.network_capacity_availability = nominal_network_capacity <= 0.0L
            ? 1.0
            : static_cast<double>(effective_network_capacity / nominal_network_capacity);
        metrics.demand_weighted_travel_time_minutes = total_demand <= 0.0L
            ? 0.0
            : static_cast<double>(weighted_travel_time / total_demand);
        results.push_back(std::move(metrics));
    }
    return results;
}

}  // namespace icarus
