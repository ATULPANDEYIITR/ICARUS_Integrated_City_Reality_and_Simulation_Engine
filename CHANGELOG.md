# Changelog

## [1.2.0] - 2026-12-23

- Added optional OD demand matrices in od_demand.csv.
- Added directed shortest-path routing and congestion-sensitive link costs.
- Added twelve deterministic method-of-successive-averages assignment iterations per hour.
- Added alternate-route use after road closures and reporting of unreachable OD trips.
- Added served/unserved trip totals, unreachable OD pair counts, and total road-link volume.
- Added a separate network scenario and OD integration/CLI tests.
- Preserved legacy link-demand behavior when OD demand is absent.

## [1.1.0] - 2026-12-23

- Added optional 24-hour demand profiles and network disruption metrics.
- Added per-road capacity factors and stronger input validation.

## [1.0.0] - 2026-12-23

- Delivered the C++17 city scenario engine, CSV loader, JSON report, CLI, demo data, tests, CI, and documentation.
