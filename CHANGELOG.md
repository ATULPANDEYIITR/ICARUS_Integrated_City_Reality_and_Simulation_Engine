# Changelog

All notable changes to ICARUS are recorded here.

## [1.0.0] - 2026-12-23

### Added

- Deterministic C++17 urban scenario simulation for hourly road demand and congestion.
- CSV inputs for zones, roads, and scheduled road disruptions.
- Validation for malformed CSV data, duplicate identifiers, unknown references, invalid ranges, and unsupported values.
- Road travel-time, disruption, service-coverage, and risk-weighted service-coverage metrics.
- Versioned JSON reports and a command-line interface.
- Demonstration scenario, automated tests, cross-platform CI, and project documentation.

### Changed

- Replaced the initialization-only C++ program with the ICARUS simulation executable.
- Removed the duplicate initialization-only Python entry point; C++17 is the canonical runtime.
