const MAX_STEPS = 10000;

export function validateReport(value) {
  if (!value || typeof value !== "object" || Array.isArray(value)) {
    throw new Error("The selected file must contain a JSON object.");
  }
  if (value.engine !== "ICARUS") {
    throw new Error("This file does not identify itself as an ICARUS report.");
  }
  if (value.schema_version !== 1) {
    throw new Error("Unsupported report schema. This dashboard currently supports ICARUS JSON schema v1.");
  }
  if (!Array.isArray(value.steps) || value.steps.length === 0 || value.steps.length > MAX_STEPS) {
    throw new Error("The report must contain between 1 and " + MAX_STEPS + " simulation steps.");
  }

  value.steps.forEach((step, index) => {
    if (!step || typeof step !== "object" || !Number.isInteger(step.step) ||
        !Number.isInteger(step.hour) || step.hour < 0 || step.hour > 23) {
      throw new Error("Simulation step " + index + " has invalid step or hour metadata.");
    }
    if (!step.metrics || typeof step.metrics !== "object" || Array.isArray(step.metrics)) {
      throw new Error("Simulation step " + index + " is missing its metrics object.");
    }
    if (!Array.isArray(step.roads)) {
      throw new Error("Simulation step " + index + " is missing its roads array.");
    }
    step.roads.forEach((road, roadIndex) => {
      if (!road || typeof road !== "object" || typeof road.id !== "string" ||
          typeof road.from_zone !== "string" || typeof road.to_zone !== "string") {
        throw new Error("Road " + roadIndex + " in step " + index + " has invalid identifiers.");
      }
      if (road.utilization !== null && road.utilization !== undefined && !finiteNumber(road.utilization)) {
        throw new Error("Road " + road.id + " in step " + index + " has invalid utilization.");
      }
    });
  });

  if (value.network_topology !== undefined && value.network_topology !== null) {
    const topology = value.network_topology;
    const countFields = ["zone_count", "road_count", "weakly_connected_components",
      "strongly_connected_components", "isolated_zones", "bridge_road_count", "articulation_zone_count"];
    countFields.forEach(field => {
      if (!Number.isInteger(topology[field]) || topology[field] < 0) {
        throw new Error("The network_topology field '" + field + "' is invalid.");
      }
    });
    ["bridge_road_ids", "articulation_zone_ids"].forEach(field => {
      if (!Array.isArray(topology[field]) || !topology[field].every(item => typeof item === "string")) {
        throw new Error("The network_topology field '" + field + "' must be a string array.");
      }
    });
  }

  return value;
}

export function finiteNumber(value) {
  return typeof value === "number" && Number.isFinite(value);
}

export function formatNumber(value, digits = 0) {
  if (!finiteNumber(value)) return "—";
  return new Intl.NumberFormat(undefined, { maximumFractionDigits: digits }).format(value);
}

export function formatPercent(value, digits = 1) {
  if (!finiteNumber(value)) return "—";
  return formatNumber(value * 100, digits) + "%";
}

export function aggregateStep(step) {
  const metrics = step.metrics;
  const odMode = metrics.od_assignment_enabled === true;
  const demand = odMode ? metrics.total_od_trips : metrics.total_demand_vehicles;
  const served = odMode ? metrics.served_od_trips :
    Math.max(0, (finiteNumber(demand) ? demand : 0) - (metrics.unserved_demand_vehicles || 0));
  return {
    demand: finiteNumber(demand) ? demand : null,
    served: finiteNumber(served) ? served : null,
    travelTime: finiteNumber(metrics.demand_weighted_travel_time_minutes) ? metrics.demand_weighted_travel_time_minutes : null,
    capacity: finiteNumber(metrics.network_capacity_availability) ? metrics.network_capacity_availability : null,
    unservedShare: finiteNumber(metrics.unserved_demand_share) ? metrics.unserved_demand_share : null,
    congestedRoads: Number.isInteger(metrics.congested_roads) ? metrics.congested_roads : 0,
    disruptedRoads: Number.isInteger(metrics.disrupted_roads) ? metrics.disrupted_roads : 0,
    closedRoads: Number.isInteger(metrics.closed_roads) ? metrics.closed_roads : 0
  };
}

export function roadStatus(road) {
  if (road.closed === true || road.utilization === null) return "closed";
  if (road.disrupted === true) return "disrupted";
  if (finiteNumber(road.utilization) && road.utilization > 1) return "congested";
  return "open";
}

export function escapeCsv(value) {
  const text = value === null || value === undefined ? "" : String(value);
  return '"' + text.replace(/"/g, '""') + '"';
}

export function roadsToCsv(roads) {
  const header = ["road_id", "from_zone", "to_zone", "demand_vehicles", "utilization",
    "travel_time_minutes", "effective_capacity_vehicles", "capacity_factor", "disrupted", "closed"];
  const rows = roads.map(road => [
    road.id, road.from_zone, road.to_zone, road.demand_vehicles, road.utilization,
    road.travel_time_minutes, road.effective_capacity_vehicles, road.capacity_factor,
    road.disrupted, road.closed
  ]);
  return [header, ...rows].map(row => row.map(escapeCsv).join(",")).join("\r\n") + "\r\n";
}
