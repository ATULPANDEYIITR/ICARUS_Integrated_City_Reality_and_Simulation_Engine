# ICARUS progress

## Current state

ICARUS 1.3.0 road-turn modelling is pushed to main.

- Current main documentation commit: 25ca9b4d9fab78817594dd7414f6ccae1951c51c
- 1.3.0 implementation commit: 9239b5e38983002a7f89652cccadf8e245eb668b
- Implementation message: feat: add road turn restrictions and junction delay modelling
- Previous implementation: 1.2.0 OD network assignment
- Original backup branch: backup-before-agent
- Original preserved commit: 90eb4c71f72e24056f402497f3553e9bf5a40bae

## Delivered

- Deterministic C++17 simulation engine and strict CSV scenario loader.
- Legacy road-link demand mode and optional hourly demand profile.
- Optional OD demand matrix with unique IDs, zone validation, and a 10,000-row input limit.
- Directed, congestion-sensitive shortest-path routing and twelve deterministic assignment iterations per simulated hour.
- Rerouting around closed roads and reporting of unreachable OD demand.
- Optional turn_restrictions.csv with ordered from-road/to-road pairs.
- Turn rules validate unique IDs, unique road pairs, known road references, and matching junction endpoints.
- Legal turns may add fixed delay; prohibited turns are omitted from path search.
- The route search tracks the incoming road so a movement rule is applied to the correct road pair.
- Turn delay is updated using the same method-of-successive-averages step as road flow.
- JSON reports turn_restrictions_enabled and total_turn_delay_vehicle_minutes. OD demand-weighted travel time includes the assigned turn delay.
- Tests cover turn penalties, prohibited turns, the resulting unserved OD demand, and invalid non-adjacent road pairs.
- README, architecture guide, scenario format, changelog, and CMake version updated to 1.3.0.

## Verification

- GitHub Actions run 51233767156 for implementation commit 9239b5e38983002a7f89652cccadf8e245eb668b:
  - Ubuntu: configure, build, and all tests passed.
  - Windows: configure, build, and all tests passed.
  - macOS: job remains queued; no build or test result is available.
- Previous 1.2.0 run 51231175384 completed Ubuntu and Windows successfully; macOS remained queued before a later push cancelled the run.
- Previous full 1.0 CI run 51227412338 passed on Ubuntu, Windows, and macOS.
- A fresh clone remains unavailable because this execution environment cannot resolve github.com. Hosted Actions checks out the pushed repository source for CI.

## Metric interpretation and limitations

- OD trip counts are not the same as link volume: one trip contributes to every road link it traverses.
- Unserved OD trips are demands for which no legal directed path is available during that hour.
- total_turn_delay_vehicle_minutes is the sum of assigned turn minutes multiplied by the corresponding trips, after the assignment averaging step.
- demand_weighted_travel_time_minutes includes link travel time and turn penalties in OD mode.
- Twelve MSA iterations provide a deterministic simplified assignment approximation, not a calibrated traffic equilibrium.
- Turn penalties are fixed values; signal timing and capacity-responsive junction delay are not modelled.
- The model does not include queues, spillback, stochastic choice, mode choice, or within-hour dynamics.
- Road capacities affect travel-time cost but are not hard flow constraints.
- ICARUS remains a local CLI and does not integrate live feeds, GIS, or dispatch controls.

## Remaining work

- Confirm the macOS hosted CI job for 1.3.0.
- Repeat the documented clean-clone build when GitHub DNS/network access is available.
- Create a release tag only when tag-capable GitHub write access is available.
