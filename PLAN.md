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
- [x] Document scenario formats, routing assumptions, output metrics, and limitations.
- [x] Push implementation to main and confirm the backup branch remains unchanged.
- [x] Verify version 1.3.0 build and tests on hosted Ubuntu and Windows.
- [ ] Verify version 1.3.0 build and tests on hosted macOS; the job remains queued.
- [ ] Complete a fresh network clone and README-only rebuild; the execution environment cannot resolve github.com.
- [ ] Publish a release tag; the connected GitHub operations do not expose tag/release creation.

## Current technical scope

1. **Legacy mode:** independent hourly demand on each road link when no OD rows are supplied.
2. **OD mode:** directed shortest-path assignment with congestion-sensitive link costs, 12 deterministic method-of-successive-averages iterations per hour, and rerouting around unavailable roads.
3. **Turn model:** optional rules for ordered pairs of roads; each rule can add a fixed penalty or prohibit the turn. Road-link-state routing ensures turn rules are evaluated using the incoming road.
4. **Reporting:** requested, served, and unserved OD trips; unreachable pairs; assigned road-link volume; total turn delay; congestion; capacity availability; service coverage.
5. **Model boundaries:** fixed turn penalties only. No signal timing, junction capacity, queues, spillback, stochastic route choice, demand elasticity, mode choice, live feeds, or within-hour dynamics. Road capacity remains a travel-time input, not a hard flow constraint.

## Scope decisions

- C++17 remains the canonical runtime.
- CSV remains the scenario input format; JSON schema version 1 is retained with additive fields.
- The simulation remains deterministic and dependency-free.
- No paid services, new infrastructure, or hosted database are introduced.
- The original commit is preserved by backup-before-agent; it is a branch, not a tag.
