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
- [x] Add unit/integration tests and CLI smoke tests for both traffic modes.
- [x] Document scenario formats, routing assumptions, output metrics, and limitations.
- [x] Push implementation to main and confirm the backup branch remains unchanged.
- [x] Verify the OD-routing build and tests on hosted Ubuntu.
- [ ] Verify the OD-routing build and tests on hosted Windows; its job is currently configuring.
- [ ] Verify the OD-routing build and tests on hosted macOS; its job is queued.
- [ ] Complete a fresh network clone and README-only rebuild; the execution environment cannot resolve github.com.
- [ ] Publish a release tag; the connected GitHub operations do not expose tag/release creation.

## Current technical scope

1. **Legacy mode:** independent hourly demand on each road link when no OD rows are supplied.
2. **OD mode:** directed shortest-path assignment with congestion-sensitive link costs, 12 deterministic method-of-successive-averages iterations per hour, and rerouting around unavailable roads.
3. **Reporting:** requested, served, and unserved OD trips; unreachable pairs; assigned road-link volume; congestion; capacity availability; service coverage.
4. **Model boundaries:** no intersection/signal model, turn restrictions, queues, spillback, stochastic route choice, demand elasticity, mode choice, live feeds, or within-hour dynamics.

## Scope decisions

- C++17 remains the canonical runtime.
- CSV remains the scenario input format; JSON schema version 1 is retained with additive fields.
- The simulation remains deterministic and dependency-free.
- No paid services, new infrastructure, or hosted database are introduced.
- The original commit is preserved by backup-before-agent; it is a branch, not a tag.
