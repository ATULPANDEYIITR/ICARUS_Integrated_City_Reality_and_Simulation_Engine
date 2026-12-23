# ICARUS progress

## Current status

The ICARUS 1.1.0 refinement is prepared on top of the verified main branch. It adds optional hourly demand configuration, disruption-resilience metrics, stronger validation for direct library callers, and additional regression tests.

## Previous delivery

- Confirmed admin and push access to main.
- Preserved the original commit on backup-before-agent.
- Delivered a dependency-free C++17 simulation engine, CSV loader, JSON reports, CLI, demo data, tests, docs, and CI.
- The hosted CI run 51227412338 passed on Ubuntu, Windows, and macOS.
- The previous final progress commit was  a4c724fb4854772d93dbd6d5b0d37b5bef0b6983.

## This refinement

- Added optional demand_profile.csv with 24 required unique hourly rows and multipliers from 0 to 10.
- Preserved the existing built-in profile when the optional file is absent.
- Added demand_profile_source to JSON report metadata.
- Added per-road capacity_factor and disrupted status to road metrics.
- Added disrupted_roads, network_capacity_availability, maximum_open_road_utilization, and unserved_demand_share to hourly aggregate metrics.
- Validated in-memory zones, roads, disruptions, and demand multipliers before simulation.
- Added regression tests for custom profiles, default fallback, duplicate hours, out-of-range multipliers, partial restrictions, full closures, and JSON fields.
- Updated architecture, scenario format, README, changelog, and project version to 1.1.0.

## Model interpretation

- Unserved demand is demand on fully closed road links only. The model does not route trips to alternate roads or build queues.
- Network capacity availability is the sum of active road-link capacities divided by the sum of nominal road-link capacities. It is not an end-to-end maximum-flow measure.
- Maximum open-road utilization is the largest demand/capacity ratio among roads that remain open.

## Verification limitations

- Direct git clone remains unavailable because this environment cannot resolve github.com.
- The new changes must pass the hosted Linux, Windows, and macOS CI matrix before being considered verified.
- No release tag operation is exposed by the connected GitHub tool.
