# Changelog

## [Unreleased]

- Added a responsive local report dashboard with step playback, metric charts, directed network schematic, road filters, and CSV export.
- Added browser-side report validation and automated Node.js tests.
- Extended cross-platform CI to test the dashboard report module.


## [1.4.0] - 2026-12-29

- Added static network topology diagnostics to JSON reports.
- Added directed strongly connected components and undirected weak components.
- Added isolated-zone, articulation-zone, and bridge-road identification.
- Used iterative graph traversals to support long road chains without recursive call-stack growth.
- Preserved parallel-road edge identity to avoid false bridge detections.
- Added focused tests for directionality, disconnected zones, parallel roads, validation, long chains, and report integration.
- Documented algorithm semantics and a prioritized urban-simulation development roadmap.

## [1.3.0] - 2026-12-23

- Added optional road-to-road turn rules with topology validation.
- Added prohibited turns and fixed junction delay penalties to OD route choice.
- Changed shortest-path search to track incoming road state so turn rules are applied correctly.
- Added demand-weighted turn-delay reporting and included turn penalties in OD travel-time estimates.
- Added tests for penalized turns, prohibited turns, unreachable OD demand, and invalid road-pair topology.
- Preserved legacy road-link demand behavior and JSON schema version 1.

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
