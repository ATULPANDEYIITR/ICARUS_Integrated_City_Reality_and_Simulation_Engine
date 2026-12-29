# ICARUS: Integrated City Reality and Simulation Engine

ICARUS is a local C++17 urban scenario simulator. It supports legacy road-link demand and optional origin-destination (OD) demand routed through a directed road network. Output is versioned JSON.

> ICARUS is a deterministic planning/education model, not a live city digital twin or calibrated traffic forecast. Do not use it as the sole basis for public-safety or infrastructure decisions.

## Features

- Validated CSV inputs for zones, directed roads, disruptions, hourly demand, optional OD trips, and optional road-to-road turn rules.
- Congestion-sensitive shortest paths with time-dependent link costs and turn penalties.
- Prohibited turns and demand-weighted junction delay in OD route assignment.
- Twelve deterministic assignment iterations per hour using method of successive averages.
- Reassignment onto alternate links when roads close or turns are prohibited.
- Served and unserved trips, unreachable pairs, turn delay, road-link volumes, congestion, and network indicators.
- Static network topology diagnostics in each JSON report: weak and strong components, isolated zones, articulation zones, and bridge roads.
- Backward-compatible link-demand mode when od_demand.csv is absent or header-only.
- CMake/CTest and GitHub Actions CI on Linux, Windows, and macOS.

## Requirements and build

CMake 3.20+ and a C++17 compiler are required.

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build --output-on-failure
~~~

## Run

Legacy road-link scenario:

~~~bash
./build/icarus --scenario-dir data/demo --steps 24 --start-hour 6 --output reports/demo.json
~~~

OD routing scenario:

~~~bash
./build/icarus --scenario-dir data/network_demo --steps 24 --start-hour 6 --output reports/network.json
~~~

Each report includes a top-level network_topology object. Strongly connected components preserve one-way road direction. Weak components, articulation zones, and bridge roads are calculated on an undirected view of the road network. These are structural diagnostics, not traffic-capacity, turn-restriction, disruption, or route-criticality predictions. See [Network analysis](docs/network-analysis.md).

## Local report dashboard

ICARUS includes a dependency-free browser dashboard for exploring generated JSON reports. Build a report with the CLI, then start a local static server from the repository root:

~~~bash
python -m http.server 8080 --directory web
~~~

Open http://localhost:8080, choose **Import report**, and select the JSON report produced by the CLI. The dashboard supports step-by-step playback, performance charts, a directed network schematic, topology indicators, road search and status filters, and filtered CSV export. For full instructions and supported report fields, see [Dashboard guide](web/README.md).

The dashboard is a local report viewer, not a live simulation control plane. It does not submit report contents to a backend, and the browser UI does not require third-party JavaScript libraries.

## OD and turn inputs

The optional od_demand.csv format is id,origin_zone,destination_zone,trips_per_hour. Each record must reference two different zones. Up to 10,000 records are supported.

The optional turn_restrictions.csv format is id,from_road_id,to_road_id,penalty_minutes,prohibited. It can add a non-negative delay or block a directed road-to-road movement. Up to 50,000 rows are supported. The two roads must meet at the same zone. Use lowercase true or false; a prohibited turn must have a zero penalty. Turn rules affect OD route assignment. See scenario format documentation.

Roads are directed. Trips with no legal route at a simulated hour are counted as unserved.

## Method and limits

ICARUS uses congestion-sensitive shortest paths and a fixed 12-iteration method-of-successive-averages assignment. It can reroute trips around unavailable roads and prohibited turns. Turn penalties are fixed input values, not signal-actuated or demand-responsive junction models.

This simplified deterministic model does not include signal timing, intersection capacity, queues, spillback, stochastic route choice, mode choice, or within-hour dynamics. Link capacity affects travel-time estimates but is not a hard flow constraint. It is not connected to live traffic, GIS, or telemetry.

The static topology analysis uses linear-time graph algorithms over the declared road network. It does not incorporate scheduled disruptions, road capacity, assigned traffic, or turn restrictions. A bridge road is a structural single-link connection in the undirected graph, not a claim that its closure will isolate traffic under every operational condition.

In OD mode, trip demand and total link volume differ because a trip can traverse multiple links. See the architecture guide for metric definitions.
