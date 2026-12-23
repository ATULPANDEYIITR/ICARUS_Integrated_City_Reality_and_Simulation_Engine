# ICARUS delivery plan

## Definition of done

- [x] Establish repository access and preserve the initial commit in a backup ref.
- [x] Define a bounded urban simulation scope based on the repository name and starter code.
- [x] Load and validate city zones, road links, and scheduled disruptions from documented CSV files.
- [x] Simulate deterministic hourly traffic demand, road capacity, travel time, and disruption effects.
- [x] Calculate population-level service coverage and risk-weighted service coverage.
- [x] Produce versioned JSON reports and a command-line interface with safe argument validation.
- [x] Add unit tests, scenario validation tests, and an executable smoke test.
- [x] Add cross-platform GitHub Actions build and test automation.
- [x] Document architecture, scenario format, setup, use, limits, and troubleshooting.
- [x] Push implementation and documentation commits to the default branch and verify the branch head.
- [x] Verify local configure, build, test, and CLI execution using the documented commands.
- [x] Verify a successful hosted CI matrix on Linux, Windows, and macOS for the implementation and project documentation.
- [ ] Complete a fresh network clone and repeat the README build; this execution environment could not resolve github.com.
- [ ] Publish a version tag/release; the connected GitHub operations do not expose tag or release creation.

## Prioritized milestones

1. Foundation and model: establish a dependency-free C++17 library, CLI, and strict input validation.
2. Simulation: calculate hourly traffic demand, capacity reductions, travel times, and city service indicators.
3. Quality: add unit tests, compiler warnings, and cross-platform CI.
4. Operations and documentation: provide sample input, JSON output, setup instructions, changelog, and progress tracking.
5. Release verification: complete any fresh-clone and release operations supported by the available environment and GitHub connection.

## Scope decisions

- C++17 is the canonical runtime because the repository already defines a CMake/C++17 build.
- The engine is deterministic and dependency-free; it is a scenario simulator, not a live city-data integration or a predictive model.
- CSV is used for editable scenario inputs, and JSON is used for versioned simulation output.
- No secrets, paid infrastructure, hosted database, or production service is required.
- The original commit is preserved by the backup-before-agent branch. It is a branch backup, not a tag.
- The latest CI run for the final progress-only commit was still processing at the last check; its Linux and Windows jobs passed and macOS remained queued. The full three-platform matrix had passed on the preceding implementation/documentation commit.
