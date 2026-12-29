# Network topology analysis

## Purpose

ICARUS reports static structural properties of the declared road network. The analysis helps identify disconnected areas and graph structures that may deserve closer review before traffic assignment or resilience modelling.

It is not a traffic-flow simulation, closure scenario, road-capacity assessment, route criticality score, or public-safety recommendation.

## Output

The top-level network_topology JSON object contains:

| Field | Meaning |
|---|---|
| zone_count | Number of declared zones. |
| road_count | Number of directed road records. |
| weakly_connected_components | Components when each road is treated as an undirected connection. |
| strongly_connected_components | Components that preserve direction; every zone in one component can reach every other zone in that component. |
| largest_weak_component_zones | Number of zones in the largest undirected component. |
| largest_strong_component_zones | Number of zones in the largest strongly connected component. |
| isolated_zones | Zones with no incoming or outgoing road record. |
| articulation_zone_count / articulation_zone_ids | Zones whose removal increases the component count in the undirected graph. |
| bridge_road_count / bridge_road_ids | Individual road records whose removal increases the component count in the undirected multigraph. |

All returned identifier arrays are sorted to make reports easier to compare.

## Algorithm and complexity

The directed graph and reverse graph are traversed with iterative Kosaraju passes to calculate strongly connected components. Weak connectivity is calculated with an iterative graph traversal. Bridge roads and articulation zones are found with an iterative Tarjan low-link traversal.

The undirected representation retains a distinct edge index for each road record. This matters when several road records connect the same two zones: removing one parallel road does not disconnect the pair when another remains.

The expected time and memory complexity is O(V + E), where V is the number of zones and E is the number of road records. Iterative traversals avoid dependence on the process call-stack depth for long chains.

## Interpretation

Strongly connected components preserve one-way road direction. Weak components, bridges, and articulation zones intentionally ignore direction. These metrics describe the declared static network only. They do not include:

- Current or future road disruptions.
- Road capacities, congestion, or assigned OD flows.
- Turn restrictions and turn penalties.
- Signal timing, intersection capacity, queues, or spillback.
- Travel-time accessibility or emergency response times.

A reported bridge road is therefore a structural indicator, not proof that closing it will isolate an operational area. A future event-aware resilience module should combine topology with road-state simulation and OD demand before presenting operational impact.

## Input validation

The analysis rejects empty or duplicate zone IDs, empty or duplicate road IDs, unknown road endpoints, and self-loop roads. Normal application execution already loads and validates scenario input before simulation. The standalone analysis API repeats the graph identity and endpoint checks because it is also callable directly from C++ code.
