# Architecture

## Flow

The CLI loads validated zones, directed roads, events, optional demand profiles, and optional OD demand. The engine applies hourly capacity changes. With OD rows, it performs congestion-sensitive shortest-path assignment; without OD rows, it retains the original road-link demand mode. JSON reports include road-level and aggregate metrics.

## OD assignment

Each OD row defines trips per hour between two distinct zones. Closed road links are removed from path search. Open-link costs use a bounded BPR-style function:

`free_flow_minutes * (1 + 0.15 * min(volume/capacity, 10)^4)`

Twelve all-or-nothing assignment iterations are performed each hour. Each iteration finds the shortest currently available path for each OD pair and updates road volumes by method of successive averages with step size `1 / iteration`. Trips with no directed path are marked unserved.

## Metrics

- `total_od_trips`: requested trips per hour after hourly scaling.
- `served_od_trips` / `unserved_od_trips`: demand with or without a directed path.
- `unreachable_od_pairs`: OD records with positive demand and no path.
- `total_link_volume_vehicles`: sum of assigned flow across all links; a trip contributes once for each link it traverses.
- `demand_weighted_travel_time_minutes`: mean modeled trip travel time among served OD trips, or link-volume-weighted mean in legacy mode.
- `network_capacity_availability`: link-weighted capacity availability, not end-to-end maximum flow.

## Limitations

The model is deterministic and simplified. It does not model turn penalties, signal timing, intersection capacity, queues, spillback, stochastic route choice, demand elasticity, mode choice, or within-hour dynamics. Link capacity influences travel time but is not a hard constraint. There are no live feeds, GIS layers, or dispatch controls.

## Compatibility

If `od_demand.csv` is absent or header-only, legacy link-demand mode is retained. JSON schema version 1 remains; OD result fields are additive.
