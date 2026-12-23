#pragma once

#include "icarus/model.hpp"

#include <filesystem>

namespace icarus {

// Loads and validates zones.csv, roads.csv, and events.csv from a scenario directory.
Scenario load_scenario(const std::filesystem::path& directory);

}  // namespace icarus
