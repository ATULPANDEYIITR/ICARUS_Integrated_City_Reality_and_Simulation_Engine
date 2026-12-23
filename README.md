# ICARUS: Integrated City Reality and Simulation Engine

ICARUS is a local, deterministic urban scenario simulator built with C++17. It models hourly road demand, network congestion, scheduled road disruptions, and population-level service coverage from small, editable CSV scenarios. Reports are emitted as versioned JSON.

> ICARUS is a scenario-planning and educational simulation. It is not connected to live city systems, does not predict actual traffic, and must not be used as the sole basis for public-safety or infrastructure decisions.

## Features

- CSV scenario inputs for city zones, roads, and scheduled disruptions.
- Strict validation of identifiers, road-to-zone references, CSV structure, numeric ranges, and finite values.
- Deterministic hourly demand profile with configurable simulation length and starting hour.
- Disruption-aware road capacity, utilization, congestion, estimated travel time, and unserved demand.
- Population-weighted and risk-weighted service coverage indicators.
- Versioned JSON output suitable for visualization or downstream analysis.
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

From the repository root, run the demonstration scenario for one day:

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
| `--scenario-dir DIR` | Directory containing the three scenario CSV files. | `data/demo` |
| `--steps N` | Number of hourly steps, from 1 to 10,000. | `24` |
| `--start-hour H` | Hour of day from 0 to 23. | `6` |
| `--output FILE` | JSON report destination. Parent directories are created. | Standard output |
| `--help` | Display command usage. | - |
| `--version` | Display engine version. | - |

Usage errors return exit code 2. Scenario, simulation, and report errors return exit code 3. A successful run returns exit code 0.

## Configure a scenario

Create a directory with `zones.csv`, `roads.csv`, and `events.csv`. Start by copying `data/demo` and editing the values. Keep all zone and road IDs unique. Road endpoints must reference existing zones. Event step intervals are start-inclusive and end-exclusive.

See [Scenario input format](docs/scenario-format.md) for full field rules and [Architecture](docs/architecture.md) for calculation assumptions and limitations.

## Output

The report is JSON schema version 1. It contains the scenario name and one result object per hourly step. Each step includes total population, demand-weighted travel time, total and unserved demand, service coverage, risk-weighted coverage, congested and closed road counts, and per-road metrics. A closed road has `utilization: null`.

## Test

```bash
ctest --test-dir build --output-on-failure
```

The test suite checks scenario loading, quoted CSV values, hourly wrap-around, disruption effects, report structure, invalid configurations, unknown zone references, and an end-to-end CLI run. For additional local memory and undefined-behaviour checks with GCC or Clang:

```bash
cmake -S . -B build-sanitize -DCMAKE_BUILD_TYPE=Debug -DICARUS_ENABLE_SANITIZERS=ON
cmake --build build-sanitize --parallel
ctest --test-dir build-sanitize --output-on-failure
```

## Configuration and environment

ICARUS currently has no environment-variable or secret requirements. `.env.example` is included as a configuration note. Scenario and report paths are supplied explicitly through command-line arguments.

## Architecture

The application is divided into a CSV parser, scenario loader, deterministic simulation engine, JSON report writer, and CLI. Shared model types are under `include/icarus`; implementation is under `src`; tests are under `tests`; the demonstration dataset is under `data/demo`. See [docs/architecture.md](docs/architecture.md).

## Deployment

ICARUS is a local command-line application. Build it with CMake and install the executable with:

```bash
cmake --install build --prefix ./install
```

The `icarus` executable and a scenario directory can then be packaged together on a compatible operating system. No server, hosted database, container, or cloud account is required. GitHub Actions builds and tests the project on Linux, Windows, and macOS for pushes and pull requests targeting `main`.

## Troubleshooting

- **CMake is too old:** install CMake 3.20 or later and rerun configuration.
- **No C++ compiler is found:** install a C++17-capable compiler and configure CMake again.
- **Scenario file cannot be opened:** verify the scenario directory and the exact filenames `zones.csv`, `roads.csv`, and `events.csv`.
- **CSV validation fails:** check the header names, column count, quoting, numeric ranges, unique IDs, and references described in [docs/scenario-format.md](docs/scenario-format.md).
- **No report appears:** use `--output` with a writable path or omit it to write to standard output.
- **A road is marked closed:** inspect active events for that road; overlapping capacity factors are multiplied.

## License

No license was added or changed as part of this implementation. Check the repository's licensing status before redistributing the project.
