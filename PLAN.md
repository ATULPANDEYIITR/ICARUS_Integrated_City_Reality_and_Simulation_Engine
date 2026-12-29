# ICARUS delivery plan

## Definition of done

- [x] Preserve the original repository state on a backup branch.
- [x] Deliver a deterministic C++17 city scenario engine with strict CSV validation.
- [x] Simulate hourly road-link demand, capacity changes, congestion, and service coverage.
- [x] Add optional 24-hour demand profiles with fallback defaults.
- [x] Add OD demand matrices and directed shortest-path assignment.
- [x] Reassign trips around closed roads when an alternative directed path exists.
- [x] Report served/unserved trips, unreachable OD pairs, road-link volumes, and network indicators.
- [x] Retain backward-compatible legacy road-link demand mode.
- [x] Add optional road-to-road turn restrictions and fixed turn penalties.
- [x] Exclude prohibited turns from OD route search.
- [x] Include demand-weighted turn delay in OD travel-time reporting.
- [x] Add tests for turn penalties, prohibited turns, and invalid road-pair topology.
- [x] Add static strongly connected component and weak-connectivity analysis.
- [x] Add isolated-zone, articulation-zone, and bridge-road diagnostics.
- [x] Integrate static topology metrics into the version 1 JSON report.
- [x] Add graph tests for directionality, parallel roads, disconnected zones, malformed references, and long chains.
- [x] Document topology semantics and limitations.
- [x] Publish the 1.4.0 development milestone on a separate branch.
- [ ] Verify the full 1.4.0 CMake build and CTest suite on hosted Ubuntu, Windows, and macOS.
- [ ] Confirm macOS hosted verification; the 1.3.0 macOS job was cancelled.
- [ ] Complete a fresh network clone and README-only rebuild.
- [ ] Publish a release tag when tag-capable GitHub write access is available.

## Current technical scope

1. **Legacy mode:** independent hourly demand on each road link when no OD rows are supplied.
2. **OD mode:** directed shortest-path assignment with congestion-sensitive link costs, 12 deterministic method-of-successive-averages iterations per hour, and rerouting around unavailable roads.
3. **Turn model:** optional rules for ordered pairs of roads; each rule can add a fixed penalty or prohibit the turn. Road-link-state routing ensures turn rules are evaluated using the incoming road.
4. **Static topology:** strongly connected components preserve direction; weak components, isolated zones, bridges, and articulation zones use an undirected view. The analysis is structural, not capacity- or event-aware.
5. **Reporting:** requested, served, and unserved OD trips; unreachable pairs; assigned road-link volume; total turn delay; congestion; capacity availability; service coverage; and static topology diagnostics.
6. **Model boundaries:** fixed turn penalties only. No signal timing, junction capacity, queues, spillback, stochastic route choice, demand elasticity, mode choice, live feeds, GIS, or within-hour dynamics. Road capacity remains a travel-time input, not a hard flow constraint.

## Scope decisions

- C++17 remains the canonical runtime.
- CSV remains the scenario input format; JSON schema version 1 is retained with additive fields.
- The simulation remains deterministic and dependency-free.
- No paid services, new infrastructure, or hosted database are introduced.
- The original commit is preserved by backup-before-agent; it is a branch, not a tag.
- Further development priorities are tracked in docs/development-roadmap.md.
