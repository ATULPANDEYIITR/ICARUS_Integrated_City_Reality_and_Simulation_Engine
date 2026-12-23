# ICARUS: Integrated City Reality and Simulation Engine

ICARUS is a local, deterministic urban scenario simulator built with C++17. It models hourly road demand, network congestion, scheduled road disruptions, and population-level service coverage from editable CSV scenarios. Reports are emitted as versioned JSON.

> ICARUS is a scenario-planning and educational simulator. It is not connected to live city systems, does not predict actual traffic, and must not be used as the sole basis for public-safety or infrastructure decisions.

## Features

- CSV inputs for city zones, roads, scheduled disruptions, and optional 24-hour demand profiles.
- Strict validation of identifiers, road-to-zone references, CSV structure, numeric ranges, and finite values.
- Deterministic hourly simulation with customizable demand multipliers for every hour.
- Disruption-aware road capacity, utilization, congestion, estimated travel time, and closed-link demand.
- Network capacity availability, maximum open-road utilization, disrupted-road counts, and unserved demand share.
- Population-weighted and risk-weighted service coverage indicators.
- Versioned JSON output with per-road disruption factors and demand-profile provenance.
- CMake build, CTest suite, sample scenario, and GitHub Actions CI for Linux, Windows, and macOS.
- No third-party runtime dependencies, credentials, or paid services.

## Requirements

- CMake 3.20 or newer.
- A C++17 compiler (GCC 10+, Clang 10+, or a current MSVC toolchain).
- Git is needed only to clone the repository.

## Build

Run these commands from the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

The executable is `build/icarus` on Linux/macOS and `build/Release/icarus.exe` with a multi-configuration Windows generator.

## Run a simulation

```bash
./build/icarus --scenario-dir data/demo --steps 24 --start-hour 6 --output reports/demo-report.json
```

On Windows PowerShell:

```powershell
.\build\Release\icarus.exe --scenario-dir data/demo --steps 24 --start-hour 6 --output reports\demo-report.json
```

Omit `--output` to print the complete JSON report to standard output. The default scenario is `data/demo`, the default duration is 24 hourly steps, and the default start hour is 06:00.

### Command-line options

| Option | Description | Default |
| --- | --- | --- |
| `--scenario-dir DIR` | Directory containing the required scenario CSV files. | `data/demo` |
| `--steps N` | Number of hourly steps, from 1 to 10,000. | `24` |
| `--start-hour H` | Hour of day from 0 to 23. | `6` |
| `--output FILE` | JSON report destination. Parent directories are created. | Standard output |
| `--help` | Display command usage. | - |
| `--version` | Display engine version. | - |

Usage errors return exit code 2. Scenario, simulation, and report errors return exit code 3. A successful run returns exit code 0.

## Configure a scenario

A scenario contains `zones.csv`, `roads.csv`, and `events.csv`. It may also contain `demand_profile.csv` to define a custom multiplier for each hour from 0 through 23. The demo includes all four files. Remove the optional profile to use the built-in demand curve.

See [Scenario input format](docs/scenario-format.md) for field rules and [Architecture](docs/architecture.md) for calculation assumptions and metric interpretation.

## Output

The report is JSON schema version 1. Each hourly step includes total population, demand-weighted travel time, total and unserved road-link demand, unserved demand share, network capacity availability, maximum open-road utilization, service coverage, risk-weighted coverage, and counts of congested, disrupted, and closed roads. Each road includes its effective capacity, active capacity factor, utilization, travel time, and disruption status.

`network_capacity_availability` is a link-weighted capacity indicator, not a maximum-flow estimate. `unserved_demand_share` counts demand on fully closed road links only; the current model does not reroute vehicles or model queues.

## Test

```bash
ctest --test-dir build --output-on-failure
```

The tests cover scenario loading, quoted CSV values, optional demand profiles, hourly demand changes, disruption metrics, full closures, invalid configurations, unknown references, and the CLI smoke run. To run address and undefined-behaviour sanitizers with GCC or Clang:

```bash
cmake -S . -B build-sanitize -DCMAKE_BUILD_TYPE=Debug -DICARUS_ENABLE_SANITIZERS=ON
cmake --build build-sanitize --parallel
ctest --test-dir build-sanitize --output-on-failure
```

## Configuration and environment

ICARUS has no environment-variable or secret requirements. `.env.example` is retained as a configuration note. Scenario and output paths are passed through command-line options.

## Architecture

The application is divided into a CSV parser, scenario loader, deterministic simulation engine, JSON report writer, and CLI. Shared model types are under `include/icarus`; implementation is under `src`; tests are under `tests`; demonstration data is under `data/demo`.

## Deployment

ICARUS is a local command-line application. Build it with CMake and install the executable with:

```bash
cmake --install build --prefix ./install
```

Package the executable with a scenario directory on a compatible operating system. No server, hosted database, container, or cloud account is required. GitHub Actions builds and tests the project on Linux, Windows, and macOS for pushes and pull requests targeting `main`.

## Troubleshooting

- **CMake is too old:** install CMake 3.20 or later and rerun configuration.
- **No C++ compiler is found:** install a C++17-capable compiler and configure CMake again.
- **Scenario file cannot be opened:** verify the scenario directory and the required CSV filenames.
- **Demand profile fails validation:** include all 24 hours exactly once and use finite multipliers between 0 and 10.
- **CSV validation fails:** check header names, column count, quoting, numeric ranges, unique IDs, and references in [docs/scenario-format.md](docs/scenario-format.md).
- **No report appears:** use `--output` with a writable path or omit it to write to standard output.

## License

No license was added or changed. Check the repository's licensing status before redistributing the project.
