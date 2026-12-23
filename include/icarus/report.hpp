#pragma once

#include "icarus/model.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace icarus {

std::string to_json(const Scenario& scenario, const std::vector<StepMetrics>& results);
void write_report(const std::filesystem::path& output, const std::string& contents);

}  // namespace icarus
