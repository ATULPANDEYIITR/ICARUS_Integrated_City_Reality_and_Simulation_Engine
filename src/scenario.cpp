#include "icarus/scenario.hpp"

#include "csv.hpp"

#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <unordered_set>

namespace icarus {
namespace {

const std::vector<std::string> zone_columns = {"id", "name", "population", "service_capacity", "baseline_risk"};
const std::vector<std::string> road_columns = {
    "id", "from_zone", "to_zone", "capacity_vehicles", "free_flow_minutes", "baseline_demand"};
const std::vector<std::string> disruption_columns = {
    "id", "road_id", "start_step", "end_step", "capacity_factor", "description"};
const std::vector<std::string> demand_profile_columns = {"hour", "multiplier"};

const std::string& field(const detail::CsvTable& table, const std::vector<std::string>& row,
                         const std::string& column) {
    return row.at(table.columns.at(column));
}

long long parse_integer(const std::string& value, const std::string& field_name,
                        const std::filesystem::path& path) {
    std::size_t consumed = 0;
    long long result = 0;
    try {
        result = std::stoll(value, &consumed);
    } catch (const std::exception&) {
        throw std::runtime_error(path.string() + ": invalid integer for '" + field_name + "': " + value);
    }
    if (consumed != value.size() || result < 0) {
        throw std::runtime_error(path.string() + ": expected a non-negative integer for '" + field_name + "'");
    }
    return result;
}

double parse_number(const std::string& value, const std::string& field_name,
                    const std::filesystem::path& path) {
    std::size_t consumed = 0;
    double result = 0.0;
    try {
        result = std::stod(value, &consumed);
    } catch (const std::exception&) {
        throw std::runtime_error(path.string() + ": invalid number for '" + field_name + "': " + value);
    }
    if (consumed != value.size() || !std::isfinite(result)) {
        throw std::runtime_error(path.string() + ": expected a finite number for '" + field_name + "'");
    }
    return result;
}

void require_text(const std::string& value, const std::string& field_name,
                  const std::filesystem::path& path) {
    if (value.empty()) {
        throw std::runtime_error(path.string() + ": field '" + field_name + "' must not be empty");
    }
}

std::size_t as_size(long long value, const std::string& field_name, const std::filesystem::path& path) {
    if (static_cast<unsigned long long>(value) >
        static_cast<unsigned long long>(std::numeric_limits<std::size_t>::max())) {
        throw std::runtime_error(path.string() + ": value for '" + field_name + "' is too large");
    }
    return static_cast<std::size_t>(value);
}

}  // namespace

Scenario load_scenario(const std::filesystem::path& directory) {
    if (!std::filesystem::is_directory(directory)) {
        throw std::runtime_error("Scenario directory does not exist: " + directory.string());
    }

    const auto zones_path = directory / "zones.csv";
    const auto roads_path = directory / "roads.csv";
    const auto events_path = directory / "events.csv";
    const auto demand_profile_path = directory / "demand_profile.csv";
    const auto zones_table = detail::read_csv(zones_path, zone_columns);
    const auto roads_table = detail::read_csv(roads_path, road_columns);
    const auto events_table = detail::read_csv(events_path, disruption_columns);

    Scenario scenario;
    scenario.name = directory.filename().string();
    if (scenario.name.empty()) {
        scenario.name = "scenario";
    }

    if (std::filesystem::exists(demand_profile_path)) {
        const auto profile_table = detail::read_csv(demand_profile_path, demand_profile_columns);
        if (profile_table.rows.size() != 24) {
            throw std::runtime_error(demand_profile_path.string() + ": exactly 24 hourly rows are required");
        }
        std::array<bool, 24> seen_hours{};
        for (const auto& row : profile_table.rows) {
            const auto hour_value = parse_integer(field(profile_table, row, "hour"), "hour", demand_profile_path);
            if (hour_value > 23) {
                throw std::runtime_error(demand_profile_path.string() + ": hour must be between 0 and 23");
            }
            const auto hour = static_cast<std::size_t>(hour_value);
            if (seen_hours[hour]) {
                throw std::runtime_error(demand_profile_path.string() + ": duplicate hour " + std::to_string(hour));
            }
            const double multiplier = parse_number(
                field(profile_table, row, "multiplier"), "multiplier", demand_profile_path);
            if (multiplier < 0.0 || multiplier > 10.0) {
                throw std::runtime_error(demand_profile_path.string() + ": multiplier must be between 0 and 10");
            }
            scenario.hourly_demand_multipliers[hour] = multiplier;
            seen_hours[hour] = true;
        }
        scenario.demand_profile_source = "csv";
    }

    std::unordered_set<std::string> zone_ids;
    long long population_total = 0;
    for (const auto& row : zones_table.rows) {
        Zone zone;
        zone.id = field(zones_table, row, "id");
        zone.name = field(zones_table, row, "name");
        require_text(zone.id, "id", zones_path);
        require_text(zone.name, "name", zones_path);
        if (!zone_ids.insert(zone.id).second) {
            throw std::runtime_error(zones_path.string() + ": duplicate zone id '" + zone.id + "'");
        }
        zone.population = parse_integer(field(zones_table, row, "population"), "population", zones_path);
        zone.service_capacity = parse_integer(field(zones_table, row, "service_capacity"), "service_capacity", zones_path);
        zone.baseline_risk = parse_number(field(zones_table, row, "baseline_risk"), "baseline_risk", zones_path);
        if (zone.population > 1000000000LL || zone.service_capacity > 1000000000LL) {
            throw std::runtime_error(zones_path.string() + ": population and service capacity must not exceed 1,000,000,000");
        }
        if (zone.baseline_risk < 0.0 || zone.baseline_risk > 1.0) {
            throw std::runtime_error(zones_path.string() + ": baseline_risk must be between 0 and 1");
        }
        if (population_total > std::numeric_limits<long long>::max() - zone.population) {
            throw std::runtime_error(zones_path.string() + ": total population overflows supported range");
        }
        population_total += zone.population;
        scenario.zones.push_back(std::move(zone));
    }
    if (scenario.zones.empty()) {
        throw std::runtime_error(zones_path.string() + ": at least one zone is required");
    }

    std::unordered_set<std::string> road_ids;
    for (const auto& row : roads_table.rows) {
        Road road;
        road.id = field(roads_table, row, "id");
        road.from_zone = field(roads_table, row, "from_zone");
        road.to_zone = field(roads_table, row, "to_zone");
        require_text(road.id, "id", roads_path);
        require_text(road.from_zone, "from_zone", roads_path);
        require_text(road.to_zone, "to_zone", roads_path);
        if (!road_ids.insert(road.id).second) {
            throw std::runtime_error(roads_path.string() + ": duplicate road id '" + road.id + "'");
        }
        if (zone_ids.count(road.from_zone) == 0 || zone_ids.count(road.to_zone) == 0) {
            throw std::runtime_error(roads_path.string() + ": road '" + road.id + "' references an unknown zone");
        }
        if (road.from_zone == road.to_zone) {
            throw std::runtime_error(roads_path.string() + ": road '" + road.id + "' cannot connect a zone to itself");
        }
        road.capacity_vehicles = parse_number(field(roads_table, row, "capacity_vehicles"), "capacity_vehicles", roads_path);
        road.free_flow_minutes = parse_number(field(roads_table, row, "free_flow_minutes"), "free_flow_minutes", roads_path);
        road.baseline_demand = parse_number(field(roads_table, row, "baseline_demand"), "baseline_demand", roads_path);
        if (road.capacity_vehicles <= 0.0 || road.capacity_vehicles > 1000000000.0 ||
            road.free_flow_minutes <= 0.0 || road.free_flow_minutes > 1000000.0 ||
            road.baseline_demand < 0.0 || road.baseline_demand > 1000000000.0) {
            throw std::runtime_error(roads_path.string() + ": road capacity and travel time must be positive; demand must be non-negative and values within supported limits");
        }
        scenario.roads.push_back(std::move(road));
    }
    if (scenario.roads.empty()) {
        throw std::runtime_error(roads_path.string() + ": at least one road is required");
    }

    std::unordered_set<std::string> event_ids;
    for (const auto& row : events_table.rows) {
        Disruption event;
        event.id = field(events_table, row, "id");
        event.road_id = field(events_table, row, "road_id");
        event.description = field(events_table, row, "description");
        require_text(event.id, "id", events_path);
        require_text(event.road_id, "road_id", events_path);
        require_text(event.description, "description", events_path);
        if (!event_ids.insert(event.id).second) {
            throw std::runtime_error(events_path.string() + ": duplicate event id '" + event.id + "'");
        }
        if (road_ids.count(event.road_id) == 0) {
            throw std::runtime_error(events_path.string() + ": event '" + event.id + "' references an unknown road");
        }
        const auto start = parse_integer(field(events_table, row, "start_step"), "start_step", events_path);
        const auto end = parse_integer(field(events_table, row, "end_step"), "end_step", events_path);
        if (end <= start) {
            throw std::runtime_error(events_path.string() + ": event end_step must be greater than start_step");
        }
        event.start_step = as_size(start, "start_step", events_path);
        event.end_step = as_size(end, "end_step", events_path);
        event.capacity_factor = parse_number(field(events_table, row, "capacity_factor"), "capacity_factor", events_path);
        if (event.capacity_factor < 0.0 || event.capacity_factor > 1.0) {
            throw std::runtime_error(events_path.string() + ": capacity_factor must be between 0 and 1");
        }
        scenario.disruptions.push_back(std::move(event));
    }

    return scenario;
}

}  // namespace icarus
