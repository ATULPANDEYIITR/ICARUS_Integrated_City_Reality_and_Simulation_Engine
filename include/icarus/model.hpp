#pragma once
#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace icarus {
struct Zone { std::string id; std::string name; long long population=0; long long service_capacity=0; double baseline_risk=0.0; };
struct Road { std::string id; std::string from_zone; std::string to_zone; double capacity_vehicles=0.0; double free_flow_minutes=0.0; double baseline_demand=0.0; };
struct Disruption { std::string id; std::string road_id; std::size_t start_step=0; std::size_t end_step=0; double capacity_factor=1.0; std::string description; };
struct OriginDestinationDemand { std::string id; std::string origin_zone; std::string destination_zone; double trips_per_hour=0.0; };
struct TurnRestriction {
    std::string id;
    std::string from_road_id;
    std::string to_road_id;
    double penalty_minutes=0.0;
    bool prohibited=false;
};
struct Scenario {
    std::string name;
    std::vector<Zone> zones;
    std::vector<Road> roads;
    std::vector<Disruption> disruptions;
    std::vector<OriginDestinationDemand> od_demands;
    std::vector<TurnRestriction> turn_restrictions;
    std::array<double,24> hourly_demand_multipliers{{
        0.65,0.65,0.65,0.65,0.65,0.65,0.95,1.35,1.35,1.35,0.95,0.95,
        0.95,0.95,0.95,0.95,1.45,1.45,1.45,0.95,0.95,0.95,0.80,0.80
    }};
    std::string demand_profile_source="built_in";
};
struct SimulationConfig { std::size_t steps=24; int start_hour=6; };
struct RoadMetrics {
    std::string id, from_zone, to_zone;
    double demand_vehicles=0.0, effective_capacity_vehicles=0.0, capacity_factor=1.0;
    double utilization=0.0, travel_time_minutes=0.0;
    bool disrupted=false, closed=false;
};
struct StepMetrics {
    std::size_t step=0; int hour=0; long long population=0;
    double demand_weighted_travel_time_minutes=0.0, total_demand_vehicles=0.0;
    double unserved_demand_vehicles=0.0, unserved_demand_share=0.0;
    double total_link_volume_vehicles=0.0, total_od_trips=0.0, served_od_trips=0.0, unserved_od_trips=0.0;
    double total_turn_delay_vehicle_minutes=0.0;
    double network_capacity_availability=1.0, maximum_open_road_utilization=0.0;
    double service_coverage=1.0, risk_weighted_service_coverage=1.0;
    std::size_t congested_roads=0, disrupted_roads=0, closed_roads=0, unreachable_od_pairs=0;
    bool od_assignment_enabled=false;
    std::vector<RoadMetrics> roads;
};
} // namespace icarus
