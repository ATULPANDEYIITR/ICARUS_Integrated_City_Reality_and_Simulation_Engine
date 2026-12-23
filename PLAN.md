# ICARUS delivery plan

## Definition of done

- [x] Establish repository access and preserve the initial commit in a backup ref.
- [x] Deliver a deterministic C++17 city scenario engine with validated CSV inputs.
- [x] Simulate hourly road demand, scheduled disruptions, congestion, and service coverage.
- [x] Add versioned JSON reporting and command-line input validation.
- [x] Add sample scenarios, unit tests, CLI smoke tests, and cross-platform CI.
- [x] Document setup, usage, scenario format, architecture, assumptions, and limitations.
- [x] Verify GCC, Clang, sanitizers, and hosted Linux/Windows/macOS builds for the 1.0 implementation.
- [x] Add optional scenario-specific hourly demand profiles with strict validation.
- [x] Add road-level disruption factors and aggregate resilience indicators.
- [x] Validate direct in-memory simulation inputs as well as CSV-loaded scenarios.
- [x] Add regression tests for custom profiles, default fallback, partial restrictions, full closures, and invalid inputs.
- [x] Verify the 1.1.0 refinement on hosted Ubuntu and Windows.
- [ ] Verify the 1.1.0 refinement on hosted macOS; its GitHub Actions job remains queued.
- [ ] Complete a fresh network clone and repeat the README build; this execution environment cannot resolve github.com.
- [ ] Publish a release tag; the available GitHub operations do not expose tag/release creation.

## Current refinement priorities

1. Keep hourly demand configurable without breaking existing scenarios.
2. Make disruption severity and network capacity changes interpretable.
3. Validate public library inputs consistently, including callers that do not use the CSV loader.
4. Keep regression coverage for custom demand profiles and full/partial closures.
5. Keep model limits explicit: no traffic rerouting, queues, live feeds, or maximum-flow calculation.

## Scope decisions

- C++17 remains the canonical runtime.
- The simulation remains deterministic and dependency-free.
- A missing demand_profile.csv uses the original built-in hourly profile.
- JSON schema version 1 is retained because the new fields are additive.
- No paid service, live data integration, hosted database, or new infrastructure is introduced.
