# Changelog

All notable changes to ICARUS are recorded here.

## [1.1.0] - 2026-12-23

### Added

- Optional 24-hour CSV demand profiles with strict coverage and range validation.
- Network capacity availability, maximum open-road utilization, disrupted-road counts, and unserved demand share.
- Per-road capacity factor and disruption status in JSON reports.
- Demand-profile provenance in JSON output.
- Regression tests for custom demand curves, default fallback, partial restrictions, full closures, and invalid profiles.

### Improved

- Validate finite in-memory hourly demand multipliers and prevent population total overflow in direct simulation calls.
- Clarify that closed-link demand is reported as unserved and that the engine does not reroute trips.

## [1.0.0] - 2026-12-23

### Added

- Deterministic C++17 urban scenario simulation for hourly road demand and congestion.
- CSV inputs for zones, roads, and scheduled disruptions.
- Validation for malformed CSV data, duplicate identifiers, unknown references, invalid ranges, and unsupported values.
- Road travel-time, disruption, service-coverage, and risk-weighted service-coverage metrics.
- Versioned JSON reports and a command-line interface.
- Demonstration scenario, automated tests, cross-platform CI, and project documentation.

### Changed

- Replaced the initialization-only C++ program with the ICARUS simulation executable.
- Removed the duplicate initialization-only Python entry point; C++17 is the canonical runtime.
