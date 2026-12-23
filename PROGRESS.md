# ICARUS progress

## Current state

ICARUS 1.2.0 OD network assignment is pushed to main.

- Main commit: 152537e43f7b9e40265d781224e8e55a1216c0d6
- Implementation commit message: feat: add origin destination network traffic assignment
- Original backup branch: backup-before-agent
- Original preserved commit: 90eb4c71f72e24056f402497f3553e9bf5a40bae

## Delivered

- Deterministic C++17 simulation engine and strict CSV scenario loader.
- Legacy road-link demand mode and optional hourly demand profile.
- Optional od_demand.csv with unique OD IDs, origin/destination zone validation, finite trip bounds, and a 10,000-row input limit.
- Directed adjacency indexing and Dijkstra shortest-path routing.
- Congestion-sensitive BPR-style route costs.
- Twelve deterministic assignment iterations per simulated hour using method of successive averages.
- Rerouting around a closed direct road when another directed path exists.
- Unserved trip counts and unreachable OD-pair reporting when no directed path exists.
- Road-link flow volumes, served/unserved OD trips, total OD demand, capacity availability, congestion and existing service coverage indicators.
- Separate data/network_demo scenario with an example direct-corridor closure.
- New OD assignment tests and a second CLI smoke test.
- README, architecture guide, scenario format, changelog, and CMake version updated to 1.2.0.

## Verification

- Hosted CI run 51231175384 for commit 152537e43f7b9e40265d781224e8e55a1216c0d6:
  - Ubuntu: configure, build, all tests passed.
  - Windows: configure was in progress at the last status check.
  - macOS: queued at the last status check.
- The OD test fixture was independently checked against the expected route shift: direct West-East link before closure; West-Central-East alternative during closure; three West-origin pairs unreachable when all West outbound links are closed.
- Earlier full 1.0 hosted CI run 51227412338 passed on Ubuntu, Windows, and macOS.
- A fresh clone is still unavailable because this execution environment cannot resolve github.com. Hosted Actions checks out the pushed repository source for CI.

## Metric interpretation and limitations

- OD trip counts are not the same as link volume: one trip contributes to every road link it traverses.
- Unserved OD trips are demands for which no directed path is available during that hour.
- Network capacity availability is link-weighted capacity availability, not end-to-end maximum flow.
- Twelve MSA iterations provide a deterministic simplified assignment approximation, not a calibrated traffic equilibrium.
- The model does not include signals, intersections, queues, spillback, turn penalties, stochastic choice, mode choice, or within-hour dynamics.
- Road capacities affect travel-time cost but are not hard flow constraints.
- ICARUS remains a local CLI and does not integrate live feeds, GIS, or dispatch controls.

## Remaining work

- Confirm the Windows and macOS hosted CI jobs for 1.2.0.
- Repeat the documented clean-clone build when GitHub DNS/network access is available.
- Create a release tag only when tag-capable GitHub write access is available.
