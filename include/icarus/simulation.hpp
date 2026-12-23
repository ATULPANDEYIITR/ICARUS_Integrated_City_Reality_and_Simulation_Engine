#pragma once

#include "icarus/model.hpp"

#include <vector>

namespace icarus {

std::vector<StepMetrics> simulate(const Scenario& scenario, const SimulationConfig& config);

}  // namespace icarus
