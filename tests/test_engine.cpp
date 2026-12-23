#include "icarus/report.hpp"
#include "icarus/scenario.hpp"
#include "icarus/simulation.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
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

void test_demo_scenario_loads() {
    const auto scenario = icarus::load_scenario(ICARUS_TEST_DATA_DIR);
    check(scenario.zones.size() == 3, "demo scenario contains three zones");
    check(scenario.roads.size() == 3, "demo scenario contains three roads");
    check(scenario.disruptions.size() == 1, "demo scenario contains one scheduled disruption");
    check(scenario.zones.at(1).name == "River, Central", "quoted CSV field preserves comma");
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
    check(results.front().service_coverage >= 0.0 && results.front().service_coverage <= 1.0,
          "service coverage remains within zero and one");
}

void test_json_report_is_well_formed_shape() {
    const auto scenario = icarus::load_scenario(ICARUS_TEST_DATA_DIR);
    icarus::SimulationConfig config;
    config.steps = 1;
    const auto report = icarus::to_json(scenario, icarus::simulate(scenario, config));
    check(report.find("\"schema_version\": 1") != std::string::npos, "JSON report has schema version");
    check(report.find("\"roads\": [") != std::string::npos, "JSON report contains road metrics");
    check(report.find("\"risk_weighted_service_coverage\"") != std::string::npos,
          "JSON report contains risk-weighted service coverage");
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
    check(results.at(1).unserved_demand_vehicles > 0.0, "closed road demand is reported as unserved");
    check(results.at(2).closed_roads == 0, "road reopens at the exclusive event end step");
    const auto report = icarus::to_json(scenario, results);
    check(report.find("\"utilization\": null") != std::string::npos,
          "closed-road utilization is represented as JSON null");
}

void test_invalid_configuration_is_rejected() {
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
    test_simulation_metrics_and_hour_cycle();
    test_json_report_is_well_formed_shape();
    test_full_closure_reports_unserved_demand_and_resumes();
    test_invalid_configuration_is_rejected();
    test_invalid_scenario_reference_is_rejected();
    if (failures != 0) {
        std::cerr << failures << " test(s) failed\n";
        return 1;
    }
    std::cout << "All ICARUS engine tests passed.\n";
    return 0;
}
