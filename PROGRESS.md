# ICARUS progress

## Current state

ICARUS 1.4.0 network topology diagnostics are committed to the development branch.

- Development branch: feat/network-topology-criticality-analysis
- Base main commit: 31f342a337783f59d184c1256d7f91018f4f24f5
- 1.4.0 implementation commit: b60257dbdb46471a46b928bbe44555587c2b9504
- Implementation message: feat: add directed network topology diagnostics
- Original backup branch: backup-before-agent
- Original preserved commit: 90eb4c71f72e24056f402497f3553e9bf5a40bae
- Main has not been modified by this development branch.

## Delivered

- Deterministic C++17 simulation engine and strict CSV scenario loader.
- Legacy road-link demand mode and optional hourly demand profile.
- Optional OD demand matrix with unique IDs, zone validation, and a 10,000-row input limit.
- Directed, congestion-sensitive shortest-path routing and twelve deterministic assignment iterations per simulated hour.
- Rerouting around closed roads and reporting of unreachable OD demand.
- Optional turn_restrictions.csv with ordered from-road/to-road pairs.
- Turn rules validate unique IDs, unique road pairs, known road references, and matching junction endpoints.
- Legal turns may add fixed delay; prohibited turns are omitted from path search.
- Turn delay is updated using the same method-of-successive-averages step as road flow.
- Static network topology analysis reports weak and strong components, isolated zones, articulation zones, and bridge roads.
- The topology module uses iterative graph traversals, preserves directed semantics for SCCs, and correctly distinguishes parallel road records.
- JSON reports include the additive network_topology object while retaining schema version 1.

## Verification

- Focused topology tests were compiled and executed locally with GCC 14.2.0, C++17, warnings enabled, AddressSanitizer, and UndefinedBehaviorSanitizer. All topology tests passed, including a 20,000-zone chain.
- A JSON smoke harness was parsed successfully with Python's json module and verified bridge-road output.
- These local checks cover the new topology and report components, not the complete existing repository build.
- Previous GitHub Actions run 51233767156 for implementation commit 9239b5e38983002a7f89652cccadf8e245eb668b:
  - Ubuntu: configure, build, and tests passed.
  - Windows: configure, build, and tests passed.
  - macOS: job was cancelled; no build or test result is available.
  - Overall run conclusion: failure because the macOS matrix job was cancelled.
- Previous full 1.0 CI run 51227412338 completed successfully on Ubuntu, Windows, and macOS.
- The new 1.4.0 hosted matrix result is pending pull-request CI.
- A fresh network clone remains unverified because the execution environment cannot resolve github.com directly.

## Metric interpretation and limitations

- Strongly connected components preserve directed road direction.
- Weak components, bridges, and articulation zones use an undirected view of road records.
- Parallel road records are distinct edges; removing one does not imply that another parallel edge is removed.
- A bridge road is a static structural indicator, not an operational criticality score or an assertion about traffic isolation.
- Topology analysis does not model capacity, assigned flow, turn restrictions, scheduled disruptions, signal timing, queues, or spillback.
- OD trip counts are not the same as link volume: one trip contributes to every road link it traverses.
- Unserved OD trips are demands for which no legal directed path is available during that hour.
- Twelve MSA iterations provide a deterministic simplified assignment approximation, not a calibrated traffic equilibrium.
- ICARUS remains a local CLI and does not integrate live feeds, GIS, or dispatch controls.

## Remaining work

- Open a pull request and verify the full 1.4.0 hosted build/test matrix, including macOS.
- Address any CI failures before merging.
- Repeat the documented clean-clone build when network access is available.
- Create a release tag only when tag-capable GitHub write access is available.
- Continue with the prioritized opportunities in docs/development-roadmap.md.
