# Architecture

## Flow

The CLI loads validated zones, directed roads, events, optional demand profiles, optional OD demand, and optional turn restrictions. The engine applies hourly road-capacity changes. With OD rows, it performs congestion-sensitive shortest-path assignment; without OD rows, it retains the original road-link demand mode. JSON reports include road-level and aggregate metrics, plus a static network topology summary.

## OD assignment

Each OD row defines trips per hour between two distinct zones. Closed road links are removed from path search. Open-link costs use a bounded BPR-style function:

free_flow_minutes * (1 + 0.15 * min(volume/capacity, 10)^4)

Twelve all-or-nothing assignment iterations are performed each hour. Each iteration finds the least-cost legal route for each OD pair and updates road volumes by method of successive averages with step size 1 / iteration.

## Turn restrictions and penalties

A turn rule applies to an ordered pair of directed roads. The first road must end at the zone where the second road begins. A prohibited movement is excluded from route search. An allowed movement can add a fixed delay in minutes to route cost.

The router uses road-link states rather than only zone states because the legal and costly next movement depends on the road used to enter the current zone. Turn delay is assigned with the same successive-averages update as road flow. The report exposes total_turn_delay_vehicle_minutes; the demand-weighted trip travel-time metric includes this delay in OD mode.

Turn rules are optional. If the file is absent or empty, route selection behaves as before. In legacy link-demand mode, road-link demand is not path-assigned, so turn rules do not change the result.

## Static network topology analysis

The reporting layer calls `analyze_network_topology` after simulation and embeds its result in the top-level `network_topology` JSON object. It is a read-only analysis of declared zones and directed roads. It does not change route choice, link costs, simulation state, or the existing step metrics.

The module builds three graph views:

- A directed graph and its reverse for strongly connected components (Kosaraju).
- An undirected multigraph for weakly connected components and isolated-zone detection.
- The same undirected multigraph for bridge-road and articulation-zone detection (iterative Tarjan low-link traversal).

Road direction is preserved for strongly connected components. The undirected view deliberately ignores direction when determining structural single-link vulnerabilities. Each undirected edge retains its original road index, so two parallel road records are not incorrectly reported as bridges. Traversals are iterative to avoid call-stack growth on long networks.

The algorithms run in O(V + E) expected time and O(V + E) memory, where V is the number of zones and E is the number of road records. Returned road and zone ID lists are sorted for stable output.

## Metrics

- total_od_trips: requested trips per hour after hourly scaling.
- served_od_trips / unserved_od_trips: demand with or without a legal directed path.
- unreachable_od_pairs: OD records with positive demand and no legal path.
- total_link_volume_vehicles: sum of assigned flow across all links; a trip contributes once for each link it traverses.
- total_turn_delay_vehicle_minutes: total assigned turn delay multiplied by trips, after the assignment averaging step.
- demand_weighted_travel_time_minutes: mean modeled trip travel time among served OD trips, including turn penalties, or link-volume-weighted mean in legacy mode.
- network_capacity_availability: link-weighted capacity availability, not end-to-end maximum flow.
- network_topology.weakly_connected_components: connected components after treating roads as undirected links.
- network_topology.strongly_connected_components: maximal sets of zones mutually reachable using directed roads.
- network_topology.bridge_road_ids: road records whose removal disconnects their undirected weak component; parallel roads are evaluated independently.
- network_topology.articulation_zone_ids: zones whose removal increases the number of undirected connected components.
- network_topology.isolated_zones: zones with no incident road records.

Topology fields describe static declared structure. They do not account for capacity, assigned flow, current events, turn restrictions, signal operation, or a time-dependent closure. They must not be presented as operational criticality or a safety assessment.

## Limitations

The model is deterministic and simplified. Turn penalties are fixed values, not a signal or junction-capacity model. It does not model signal timing, intersection capacity, queues, spillback, stochastic route choice, demand elasticity, mode choice, or within-hour dynamics. Link capacity influences travel time but is not a hard constraint. There are no live feeds, GIS layers, or dispatch controls.

## Compatibility

If od_demand.csv is absent or header-only, legacy link-demand mode is retained. If turn_restrictions.csv is absent or header-only, there are no turn rules. JSON schema version 1 remains; network_topology is an additive top-level object.
