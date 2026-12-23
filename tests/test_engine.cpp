#include "icarus/report.hpp"
#include "icarus/scenario.hpp"
#include "icarus/simulation.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {

int failures = 0;

void check(bool condition, const std::string& message) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << message << '\n';
    }
}

std::filesystem::path make_temporary_scenario(const std::string& name) {
    const auto temporary = std::filesystem::temp_directory_path() / name;
    std::filesystem::remove_all(temporary);
    std::filesystem::create_directories(temporary);
    for (const auto* filename : {"zones.csv", "roads.csv", "events.csv"}) {
        std::filesystem::copy_file(
            std::filesystem::path(ICARUS_TEST_DATA_DIR) / filename,
            temporary / filename,
            std::filesystem::copy_options::overwrite_existing);
    }
    return temporary;
}

void test_demo_scenario_loads() {
    const auto scenario = icarus::load_scenario(ICARUS_TEST_DATA_DIR);
    check(scenario.zones.size() == 3, "demo scenario contains three zones");
    check(scenario.roads.size() == 3, "demo scenario contains three roads");
    check(scenario.disruptions.size() == 1, "demo scenario contains one scheduled disruption");
    check(scenario.zones.at(1).name == "River, Central", "quoted CSV field preserves comma");
    check(scenario.demand_profile_source == "csv", "demo scenario declares its hourly demand profile source");
    check(std::abs(scenario.hourly_demand_multipliers.at(7) - 1.35) < 1e-9,
          "demo scenario loads its configured morning peak multiplier");
}

void test_default_demand_profile_is_used_when_file_is_absent() {
    const auto temporary = make_temporary_scenario("icarus-default-demand-profile-test");
    std::filesystem::remove(temporary / "demand_profile.csv");
    const auto scenario = icarus::load_scenario(temporary);
    check(scenario.demand_profile_source == "built_in", "missing profile uses the built-in demand curve");
    check(std::abs(scenario.hourly_demand_multipliers.at(7) - 1.35) < 1e-9,
          "built-in profile preserves the existing morning peak");
    std::filesystem::remove_all(temporary);
}

void test_custom_demand_profile_changes_hourly_demand() {
    auto scenario = icarus::load_scenario(ICARUS_TEST_DATA_DIR);
    scenario.hourly_demand_multipliers.at(6) = 2.0;
    scenario.hourly_demand_multipliers.at(7) = 0.5;

    icarus::SimulationConfig config;
    config.steps = 2;
    config.start_hour = 6;
    const auto results = icarus::simulate(scenario, config);
    const double first_hour_demand = results.at(0).roads.at(0).demand_vehicles;
    const double second_hour_demand = results.at(1).roads.at(0).demand_vehicles;
    check(std::abs(first_hour_demand - 1520.0) < 1e-9,
          "custom profile applies the multiplier to baseline road demand");
    check(std::abs(second_hour_demand - 380.0) < 1e-9,
          "custom profile applies a different multiplier in the next hour");
    check(std::abs(first_hour_demand / second_hour_demand - 4.0) < 1e-9,
          "hourly demand ratio follows the configured profile");
}

void test_custom_profile_file_is_validated() {
    const auto temporary = make_temporary_scenario("icarus-invalid-demand-profile-test");
    {
        std::ofstream profile(temporary / "demand_profile.csv");
        profile << "hour,multiplier\n";
        for (int hour = 0; hour < 24; ++hour) {
            const int written_hour = hour == 23 ? 22 : hour;
            profile << written_hour << ",1.0\n";
        }
    }

    bool duplicate_hour_rejected = false;
    try {
        (void)icarus::load_scenario(temporary);
    } catch (const std::runtime_error&) {
        duplicate_hour_rejected = true;
    }
    check(duplicate_hour_rejected, "duplicate hour in a custom profile is rejected");

    {
        std::ofstream profile(temporary / "demand_profile.csv", std::ios::trunc);
        profile << "hour,multiplier\n";
        for (int hour = 0; hour < 24; ++hour) {
            profile << hour << ',' << (hour == 5 ? 10.1 : 1.0) << '\n';
        }
    }
    bool invalid_multiplier_rejected = false;
    try {
        (void)icarus::load_scenario(temporary);
    } catch (const std::runtime_error&) {
        invalid_multiplier_rejected = true;
    }
    check(invalid_multiplier_rejected, "custom profile multiplier above ten is rejected");
    std::filesystem::remove_all(temporary);
}

void test_simulation_metrics_and_hour_cycle() {
    const auto scenario = icarus::load_scenario(ICARUS_TEST_DATA_DIR);
    icarus::SimulationConfig config;
    config.steps = 24;
    config.start_hour = 7;
    const auto results = icarus::simulate(scenario, config);
    check(results.size() == 24, "simulation returns requested number of steps");
    check(results.front().hour == 7, "simulation starts at requested hour");
    check(results.back().hour == 6, "hour wraps after midnight");
    check(results.front().population == 125000, "population aggregates across zones");
    check(results.front().congested_roads >= 1, "peak-hour traffic can exceed road capacity");
    check(results.at(8).closed_roads == 0, "partial disruption does not close the road");
    check(results.at(8).roads.at(1).effective_capacity_vehicles <
              results.front().roads.at(1).effective_capacity_vehicles,
          "scheduled disruption reduces road capacity during its active steps");
    check(results.at(8).disrupted_roads == 1, "partial disruption is counted at network level");
    check(std::abs(results.at(8).roads.at(1).capacity_factor - 0.35) < 1e-9,
          "road metrics expose the active disruption capacity factor");
    check(std::abs(results.at(8).network_capacity_availability - (1745.0 / 2200.0)) < 1e-6,
          "network capacity availability reflects the partial road restriction");
    check(results.at(8).unserved_demand_share == 0.0,
          "a partially restricted road does not count its demand as unserved");
    check(results.at(8).maximum_open_road_utilization > 1.0,
          "maximum open-road utilization identifies an overloaded link");
    check(results.front().service_coverage >= 0.0 && results.front().service_coverage <= 1.0,
          "service coverage remains within zero and one");
}

void test_json_report_includes_resilience_metrics() {
    const auto scenario = icarus::load_scenario(ICARUS_TEST_DATA_DIR);
    icarus::SimulationConfig config;
    config.steps = 1;
    const auto report = icarus::to_json(scenario, icarus::simulate(scenario, config));
    check(report.find("\"schema_version\": 1") != std::string::npos, "JSON report has schema version");
    check(report.find("\"roads\": [") != std::string::npos, "JSON report contains road metrics");
    check(report.find("\"risk_weighted_service_coverage\"") != std::string::npos,
          "JSON report contains risk-weighted service coverage");
    check(report.find("\"network_capacity_availability\"") != std::string::npos,
          "JSON report includes network capacity availability");
    check(report.find("\"maximum_open_road_utilization\"") != std::string::npos,
          "JSON report includes maximum open-road utilization");
    check(report.find("\"capacity_factor\"") != std::string::npos,
          "JSON report includes per-road capacity factors");
    check(report.find("\"demand_profile_source\": \"csv\"") != std::string::npos,
          "JSON report records demand profile provenance");
    check(report.find("River, Central") == std::string::npos,
          "zone labels are not accidentally emitted as unrequested free text");
}

void test_full_closure_reports_unserved_demand_and_resumes() {
    auto scenario = icarus::load_scenario(ICARUS_TEST_DATA_DIR);
    icarus::Disruption closure;
    closure.id = "TEST-CLOSURE";
    closure.road_id = "R02";
    closure.start_step = 1;
    closure.end_step = 2;
    closure.capacity_factor = 0.0;
    closure.description = "test closure";
    scenario.disruptions.push_back(closure);

    icarus::SimulationConfig config;
    config.steps = 3;
    const auto results = icarus::simulate(scenario, config);
    check(results.at(0).closed_roads == 0, "road is open before disruption interval");
    check(results.at(1).closed_roads == 1, "zero capacity factor closes the scheduled road");
    check(results.at(1).disrupted_roads == 1, "full closure is counted as a disruption");
    check(results.at(1).unserved_demand_vehicles > 0.0, "closed road demand is reported as unserved");
    check(results.at(1).unserved_demand_share > 0.0 && results.at(1).unserved_demand_share < 1.0,
          "unserved demand share is a fraction of total link demand");
    check(std::abs(results.at(1).network_capacity_availability - (1500.0 / 2200.0)) < 1e-6,
          "full closure reduces network capacity availability");
    check(results.at(1).roads.at(1).capacity_factor == 0.0 && results.at(1).roads.at(1).closed,
          "closed road exposes zero capacity factor and closed status");
    check(results.at(2).closed_roads == 0, "road reopens at the exclusive event end step");
    const auto report = icarus::to_json(scenario, results);
    check(report.find("\"utilization\": null") != std::string::npos,
          "closed-road utilization is represented as JSON null");
}

void test_invalid_configuration_and_profile_are_rejected() {
    const auto scenario = icarus::load_scenario(ICARUS_TEST_DATA_DIR);
    bool rejected_steps = false;
    try {
        icarus::SimulationConfig config;
        config.steps = 0;
        (void)icarus::simulate(scenario, config);
    } catch (const std::invalid_argument&) {
        rejected_steps = true;
    }
    check(rejected_steps, "zero simulation steps are rejected");

    bool rejected_hour = false;
    try {
        icarus::SimulationConfig config;
        config.start_hour = 24;
        (void)icarus::simulate(scenario, config);
    } catch (const std::invalid_argument&) {
        rejected_hour = true;
    }
    check(rejected_hour, "invalid start hour is rejected");

    auto invalid_profile_scenario = scenario;
    invalid_profile_scenario.hourly_demand_multipliers.at(3) =
        std::numeric_limits<double>::quiet_NaN();
    bool rejected_profile = false;
    try {
        (void)icarus::simulate(invalid_profile_scenario, {});
    } catch (const std::invalid_argument&) {
        rejected_profile = true;
    }
    check(rejected_profile, "non-finite in-memory demand multiplier is rejected");
}

void test_invalid_scenario_reference_is_rejected() {
    const auto temporary = std::filesystem::temp_directory_path() / "icarus-invalid-scenario-test";
    std::filesystem::remove_all(temporary);
    std::filesystem::create_directories(temporary);
    {
        std::ofstream zones(temporary / "zones.csv");
        zones << "id,name,population,service_capacity,baseline_risk\nA,Alpha,100,100,0.1\n";
        std::ofstream roads(temporary / "roads.csv");
        roads << "id,from_zone,to_zone,capacity_vehicles,free_flow_minutes,baseline_demand\n"
              << "R1,A,UNKNOWN,100,5,20\n";
        std::ofstream events(temporary / "events.csv");
        events << "id,road_id,start_step,end_step,capacity_factor,description\n";
    }
    bool rejected = false;
    try {
        (void)icarus::load_scenario(temporary);
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    std::filesystem::remove_all(temporary);
    check(rejected, "roads referencing unknown zones are rejected");
}

}  // namespace

int main() {
    test_demo_scenario_loads();
    test_default_demand_profile_is_used_when_file_is_absent();
    test_custom_demand_profile_changes_hourly_demand();
    test_custom_profile_file_is_validated();
    test_simulation_metrics_and_hour_cycle();
    test_json_report_includes_resilience_metrics();
    test_full_closure_reports_unserved_demand_and_resumes();
    test_invalid_configuration_and_profile_are_rejected();
    test_invalid_scenario_reference_is_rejected();
    if (failures != 0) {
        std::cerr << failures << " test(s) failed\n";
        return 1;
    }
    std::cout << "All ICARUS engine tests passed.\n";
    return 0;
}
