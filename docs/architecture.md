# Architecture

## Runtime flow

1. The command-line application parses scenario, step-count, start-hour, and output options.
2. The scenario loader reads zones, roads, and events and optionally reads an hourly demand profile.
3. The simulation engine applies hourly demand multipliers and active disruption capacity factors to every road.
4. The engine calculates road utilization, travel time, congestion, disruption status, network capacity availability, and service coverage.
5. The report module serializes the results as JSON schema version 1 and writes to standard output or a requested file.

## Components

- `include/icarus/model.hpp`: shared domain, demand-profile, and result types.
- `src/csv.cpp`: quoted CSV parsing and schema checks.
- `src/scenario.cpp`: scenario loading and validation, including optional demand profiles.
- `src/simulation.cpp`: deterministic hourly simulation and resilience metrics.
- `src/report.cpp`: JSON serialization and report file writing.
- `src/main.cpp`: command-line interface and error handling.
- `tests/test_engine.cpp`: unit, demand profile, scenario validation, and closure tests.

## Simulation assumptions

- One simulation step represents one hour.
- Event intervals are start-inclusive and end-exclusive.
- Hourly demand is each road's baseline demand multiplied by the scenario's multiplier for that hour.
- If `demand_profile.csv` is absent, the built-in 24-hour profile is used. If present, it must define exactly one multiplier for every hour from 0 through 23.
- Multiple active events on one road multiply their capacity factors.
- The engine does not reroute traffic when a link is congested or closed; demand on a fully closed link is reported as unserved.
- `unserved_demand_share` is unserved road-link demand divided by total road-link demand. It measures demand assigned to completely closed links; it is not a queue or a traffic assignment result.
- `network_capacity_availability` is the sum of effective road-link capacities divided by the sum of their nominal capacities. It is a link-weighted availability indicator, not an end-to-end maximum-flow estimate.
- `maximum_open_road_utilization` is the highest demand/capacity ratio among open road links. A value greater than 1 indicates demand above modeled hourly link capacity.
- Travel time uses a bounded Bureau of Public Roads-style function: `free_flow_minutes * (1 + 0.15 * utilization^4)`. Utilization is capped at 10 only for the travel-time calculation to keep extreme inputs numerically bounded.
- A completely closed road receives a reporting penalty of five times free-flow travel time and a JSON `null` utilization.
- Service coverage is the population-weighted share covered by each zone's service capacity. Risk-weighted coverage weights each zone by population multiplied by `1 + baseline_risk`.
- No live feeds, GIS layers, real-time control systems, predictive claims, or operational dispatch functions are included.

## Design constraints

The core has no third-party runtime dependency. It uses the C++17 standard library and CMake. CSV is intentionally small and explicit; quoted commas and escaped quotes are supported, but multiline quoted cells are not. JSON output is UTF-8 text and includes a `schema_version` field. The additional JSON fields are additive within schema version 1.
