# Architecture

## Runtime flow

1. The command-line application parses scenario, step-count, start-hour, and output options.
2. The scenario loader reads `zones.csv`, `roads.csv`, and `events.csv` and validates headers, row widths, identifiers, references, numeric ranges, and finite values.
3. The simulation engine applies a deterministic hourly demand profile and active disruption capacity factors to each road.
4. The engine calculates road utilization, travel time, congestion, closed-road demand, population coverage, and risk-weighted service coverage.
5. The report module serializes results as JSON schema version 1 and writes to standard output or a requested file.

## Components

- `include/icarus/model.hpp`: shared domain and result types.
- `src/csv.cpp`: quoted CSV parsing and schema checks.
- `src/scenario.cpp`: scenario loading and validation.
- `src/simulation.cpp`: deterministic hourly simulation and metrics.
- `src/report.cpp`: JSON serialization and report file writing.
- `src/main.cpp`: command-line interface and error handling.
- `tests/test_engine.cpp`: unit and scenario validation tests.

## Simulation assumptions

- One simulation step represents one hour.
- Event intervals are start-inclusive and end-exclusive.
- Simulated road demand is each link's baseline demand multiplied by a fixed hour-of-day profile.
- Multiple active events on one road multiply their capacity factors.
- The engine does not reroute traffic when a link is congested or closed; closed-link demand is reported as unserved.
- Travel time uses a bounded Bureau of Public Roads-style function: `free_flow_minutes * (1 + 0.15 * utilization^4)`. Utilization is capped at 10 only for the travel-time calculation to keep extreme inputs numerically bounded.
- A completely closed road receives a reporting penalty of five times free-flow travel time and a JSON `null` utilization.
- Service coverage is the population-weighted share covered by each zone's service capacity. Risk-weighted coverage weights each zone by population multiplied by `1 + baseline_risk`.
- No live feeds, GIS layers, real-time control systems, forecasting claims, or operational dispatch functions are included.

## Design constraints

The core has no third-party runtime dependency. It uses the C++17 standard library and CMake. CSV is intentionally small and explicit; quoted commas and escaped quotes are supported, but multiline quoted cells are not. JSON output is UTF-8 text and includes a `schema_version` field for downstream consumers.
