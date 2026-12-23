#include "icarus/report.hpp"
#include "icarus/scenario.hpp"
#include "icarus/simulation.hpp"

#include <exception>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

constexpr const char* version = ICARUS_VERSION;

void print_usage(std::ostream& output) {
    output << "ICARUS - Integrated City Reality and Simulation Engine\n\n"
           << "Usage: icarus [options]\n\n"
           << "Options:\n"
           << "  --scenario-dir DIR  Directory containing zones.csv, roads.csv, events.csv (default: data/demo)\n"
           << "  --steps N           Number of hourly simulation steps, 1-10000 (default: 24)\n"
           << "  --start-hour H      Starting hour of day, 0-23 (default: 6)\n"
           << "  --output FILE       Write the JSON report to FILE (default: stdout)\n"
           << "  --help              Show this help text\n"
           << "  --version           Show the engine version\n";
}

void ensure_output_is_not_scenario_input(const std::string& output_path,
                                         const std::string& scenario_directory) {
    const auto normalized_output = std::filesystem::weakly_canonical(output_path);
    const auto normalized_directory = std::filesystem::weakly_canonical(scenario_directory);
    for (const auto* filename : {"zones.csv", "roads.csv", "events.csv"}) {
        const auto input_path = std::filesystem::weakly_canonical(normalized_directory / filename);
        if (normalized_output == input_path) {
            throw std::invalid_argument("report output must not overwrite a scenario input file: " + output_path);
        }
    }
}

long long parse_integer_argument(const std::string& value, const std::string& option) {
    std::size_t consumed = 0;
    long long parsed = 0;
    try {
        parsed = std::stoll(value, &consumed);
    } catch (const std::exception&) {
        throw std::invalid_argument(option + " requires an integer value");
    }
    if (consumed != value.size()) {
        throw std::invalid_argument(option + " requires an integer value");
    }
    return parsed;
}

}  // namespace

int main(int argc, char* argv[]) {
    std::string scenario_directory = "data/demo";
    std::string output_path;
    icarus::SimulationConfig config;

    try {
        for (int index = 1; index < argc; ++index) {
            const std::string argument = argv[index];
            if (argument == "--help") {
                print_usage(std::cout);
                return 0;
            }
            if (argument == "--version") {
                std::cout << "ICARUS " << version << '\n';
                return 0;
            }
            if (argument == "--scenario-dir" || argument == "--steps" ||
                argument == "--start-hour" || argument == "--output") {
                if (index + 1 >= argc) {
                    throw std::invalid_argument(argument + " requires a value");
                }
                const std::string value = argv[++index];
                if (argument == "--scenario-dir") {
                    scenario_directory = value;
                } else if (argument == "--output") {
                    output_path = value;
                } else if (argument == "--steps") {
                    const auto parsed = parse_integer_argument(value, argument);
                    if (parsed < 1 || parsed > 10000) {
                        throw std::invalid_argument("--steps must be between 1 and 10000");
                    }
                    config.steps = static_cast<std::size_t>(parsed);
                } else {
                    const auto parsed = parse_integer_argument(value, argument);
                    if (parsed < 0 || parsed > 23) {
                        throw std::invalid_argument("--start-hour must be between 0 and 23");
                    }
                    config.start_hour = static_cast<int>(parsed);
                }
            } else {
                throw std::invalid_argument("Unknown option: " + argument);
            }
        }

        const auto scenario = icarus::load_scenario(scenario_directory);
        const auto results = icarus::simulate(scenario, config);
        const auto report = icarus::to_json(scenario, results);
        if (output_path.empty()) {
            std::cout << report;
        } else {
            ensure_output_is_not_scenario_input(output_path, scenario_directory);
            icarus::write_report(output_path, report);
            std::cout << "Wrote " << results.size() << " simulation steps to " << output_path << '\n';
        }
        return 0;
    } catch (const std::invalid_argument& error) {
        std::cerr << "Usage error: " << error.what() << "\n\n";
        print_usage(std::cerr);
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "ICARUS error: " << error.what() << '\n';
        return 3;
    }
}
