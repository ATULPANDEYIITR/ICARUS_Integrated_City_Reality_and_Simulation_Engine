# ICARUS: Integrated City Reality and Simulation Engine

ICARUS is a local C++17 urban scenario simulator. It supports legacy road-link demand and optional origin-destination (OD) demand routed through a directed road network. Output is versioned JSON.

> ICARUS is a deterministic planning/education model, not a live city digital twin or calibrated traffic forecast. Do not use it as the sole basis for public-safety or infrastructure decisions.

## Features

- Validated CSV inputs for zones, directed roads, disruptions, hourly demand, and optional OD trips.
- Congestion-sensitive shortest paths with time-dependent link costs.
- Twelve deterministic assignment iterations per hour using method of successive averages.
- Reassignment onto alternate links when roads close.
- Served and unserved trips, unreachable pairs, road-link volumes, congestion, and network indicators.
- Backward-compatible link-demand mode when `od_demand.csv` is absent or empty.
- CMake/CTest and GitHub Actions CI on Linux, Windows, and macOS.

## Requirements and build

CMake 3.20+ and a C++17 compiler are required.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build --output-on-failure
```

## Run

Legacy road-link scenario:

```bash
./build/icarus --scenario-dir data/demo --steps 24 --start-hour 6 --output reports/demo.json
```

OD routing scenario:

```bash
./build/icarus --scenario-dir data/network_demo --steps 24 --start-hour 6 --output reports/network.json
```

## OD input

The optional `od_demand.csv` format is `id,origin_zone,destination_zone,trips_per_hour`. Each record must reference two different zones. Up to 10,000 records are supported. Roads are directed. Trips with no path at that hour are counted as unserved. See [scenario format](docs/scenario-format.md).

## Method and limits

ICARUS uses congestion-sensitive shortest paths and a fixed 12-iteration method-of-successive-averages assignment. It can reroute trips around closed roads when an alternate directed route exists.

This simplified deterministic model does not include intersection delay, signal timing, queues, spillback, turn restrictions, stochastic route choice, mode choice, or within-hour dynamics. Link capacity affects travel-time estimates but is not a hard flow constraint. It is not connected to live traffic, GIS, or telemetry.

In OD mode, trip demand and total link volume differ because a trip can traverse multiple links. See [architecture](docs/architecture.md) for metric definitions.
