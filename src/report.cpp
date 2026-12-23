#include "icarus/report.hpp"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <system_error>

namespace icarus {
namespace {

std::string escape_json(const std::string& value) {
    std::ostringstream escaped;
    for (const char raw_character : value) {
        const auto character = static_cast<unsigned char>(raw_character);
        switch (character) {
            case '"': escaped << "\\\""; break;
            case '\\': escaped << "\\\\"; break;
            case '\b': escaped << "\\b"; break;
            case '\f': escaped << "\\f"; break;
            case '\n': escaped << "\\n"; break;
            case '\r': escaped << "\\r"; break;
            case '\t': escaped << "\\t"; break;
            default:
                if (character < 0x20) {
                    const char digits[] = "0123456789abcdef";
                    escaped << "\\u00" << digits[(character >> 4U) & 0x0FU] << digits[character & 0x0FU];
                } else {
                    escaped << static_cast<char>(character);
                }
        }
    }
    return escaped.str();
}

}  // namespace

std::string to_json(const Scenario& scenario, const std::vector<StepMetrics>& results) {
    std::ostringstream output;
    output << std::fixed << std::setprecision(4);
    output << "{\n  \"engine\": \"ICARUS\",\n"
           << "  \"schema_version\": 1,\n"
           << "  \"scenario\": \"" << escape_json(scenario.name) << "\",\n"
           << "  \"demand_profile_source\": \"" << escape_json(scenario.demand_profile_source) << "\",\n"
           << "  \"steps\": [\n";

    for (std::size_t index = 0; index < results.size(); ++index) {
        const auto& step = results[index];
        output << "    {\n"
               << "      \"step\": " << step.step << ",\n"
               << "      \"hour\": " << step.hour << ",\n"
               << "      \"population\": " << step.population << ",\n"
               << "      \"metrics\": {\n"
               << "        \"demand_weighted_travel_time_minutes\": " << step.demand_weighted_travel_time_minutes << ",\n"
               << "        \"total_demand_vehicles\": " << step.total_demand_vehicles << ",\n"
               << "        \"unserved_demand_vehicles\": " << step.unserved_demand_vehicles << ",\n"
               << "        \"unserved_demand_share\": " << step.unserved_demand_share << ",\n"
               << "        \"network_capacity_availability\": " << step.network_capacity_availability << ",\n"
               << "        \"maximum_open_road_utilization\": " << step.maximum_open_road_utilization << ",\n"
               << "        \"service_coverage\": " << step.service_coverage << ",\n"
               << "        \"risk_weighted_service_coverage\": " << step.risk_weighted_service_coverage << ",\n"
               << "        \"congested_roads\": " << step.congested_roads << ",\n"
               << "        \"disrupted_roads\": " << step.disrupted_roads << ",\n"
               << "        \"closed_roads\": " << step.closed_roads << "\n"
               << "      },\n"
               << "      \"roads\": [\n";
        for (std::size_t road_index = 0; road_index < step.roads.size(); ++road_index) {
            const auto& road = step.roads[road_index];
            output << "        {\"id\": \"" << escape_json(road.id)
                   << "\", \"from_zone\": \"" << escape_json(road.from_zone)
                   << "\", \"to_zone\": \"" << escape_json(road.to_zone)
                   << "\", \"demand_vehicles\": " << road.demand_vehicles
                   << ", \"effective_capacity_vehicles\": " << road.effective_capacity_vehicles
                   << ", \"capacity_factor\": " << road.capacity_factor
                   << ", \"utilization\": ";
            if (road.closed) {
                output << "null";
            } else {
                output << road.utilization;
            }
            output << ", \"travel_time_minutes\": " << road.travel_time_minutes
                   << ", \"disrupted\": " << (road.disrupted ? "true" : "false")
                   << ", \"closed\": " << (road.closed ? "true" : "false") << "}";
            if (road_index + 1 != step.roads.size()) {
                output << ',';
            }
            output << '\n';
        }
        output << "      ]\n    }";
        if (index + 1 != results.size()) {
            output << ',';
        }
        output << '\n';
    }
    output << "  ]\n}\n";
    return output.str();
}

void write_report(const std::filesystem::path& output_path, const std::string& contents) {
    if (output_path.empty()) {
        throw std::invalid_argument("output path must not be empty");
    }
    const auto parent = output_path.parent_path();
    if (!parent.empty()) {
        std::error_code directory_error;
        std::filesystem::create_directories(parent, directory_error);
        if (directory_error) {
            throw std::runtime_error("Cannot create report directory: " + directory_error.message());
        }
    }

    auto temporary_path = output_path;
    temporary_path += ".tmp";
    if (std::filesystem::exists(temporary_path)) {
        throw std::runtime_error("Refusing to overwrite an existing temporary report: " + temporary_path.string());
    }
    {
        std::ofstream file(temporary_path, std::ios::binary | std::ios::trunc);
        if (!file) {
            throw std::runtime_error("Cannot create report file: " + temporary_path.string());
        }
        file << contents;
        file.flush();
        if (!file) {
            throw std::runtime_error("Failed while writing report file: " + temporary_path.string());
        }
    }

    if (std::filesystem::is_directory(output_path)) {
        std::error_code cleanup_error;
        std::filesystem::remove(temporary_path, cleanup_error);
        throw std::runtime_error("Report output path is a directory: " + output_path.string());
    }

    auto backup_path = output_path;
    backup_path += ".bak";
    const bool had_existing_report = std::filesystem::exists(output_path);
    if (had_existing_report && std::filesystem::exists(backup_path)) {
        std::error_code cleanup_error;
        std::filesystem::remove(temporary_path, cleanup_error);
        throw std::runtime_error("Refusing to replace report because backup path already exists: " + backup_path.string());
    }

    std::error_code operation_error;
    if (had_existing_report) {
        std::filesystem::rename(output_path, backup_path, operation_error);
        if (operation_error) {
            std::error_code cleanup_error;
            std::filesystem::remove(temporary_path, cleanup_error);
            throw std::runtime_error("Cannot preserve existing report before replacement: " + operation_error.message());
        }
    }

    std::filesystem::rename(temporary_path, output_path, operation_error);
    if (operation_error) {
        if (had_existing_report) {
            std::error_code restore_error;
            std::filesystem::rename(backup_path, output_path, restore_error);
        }
        std::error_code cleanup_error;
        std::filesystem::remove(temporary_path, cleanup_error);
        throw std::runtime_error("Cannot finalize report file: " + operation_error.message());
    }

    if (had_existing_report) {
        std::error_code cleanup_error;
        std::filesystem::remove(backup_path, cleanup_error);
    }
}

}  // namespace icarus
