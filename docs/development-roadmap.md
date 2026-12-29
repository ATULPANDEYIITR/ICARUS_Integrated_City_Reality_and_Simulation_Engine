# ICARUS development roadmap

This roadmap is based on the current C++17 command-line simulator, its CSV scenario loader, OD assignment engine, JSON reporting, CTest suite, and GitHub Actions workflow. Items are intentionally tied to urban-network simulation rather than generic enterprise modules.

## Delivered in the current development branch

- Added a responsive local browser report explorer for the existing ICARUS JSON contract.
- Added dynamic step playback, metric trend charts, a directed network schematic, road filtering, and CSV export.
- Kept the dashboard dependency-free and local-first; no report API or hosted database is introduced.

## Delivered in 1.4.0

- Static directed strongly connected component analysis.
- Undirected weak-component and isolated-zone analysis.
- Bridge-road and articulation-zone diagnostics with parallel-edge correctness.
- Iterative graph traversals with O(V + E) expected time and memory.
- Additive JSON report integration and focused graph-analysis tests.

## Prioritized opportunities

| Priority | Area | Development opportunity | Expected engineering value |
|---|---|---|---|
| P0 | Testing / DevOps | Keep the full Ubuntu, Windows, and macOS CI matrix green, including dashboard module tests. | Reliable cross-platform release gate. |
| P1 | Architecture | Add event-aware road criticality by comparing baseline and closure simulations. | Move from static topology flags to scenario-specific impact analysis. |
| P1 | Algorithms | Add turn-aware reachability diagnostics. | Detect paths that are topologically connected but unusable under turn rules. |
| P1 | Analytics | Rank closure scenarios by unserved OD demand and travel-time change. | Quantify network disruption impact without calling static bridges operationally critical. |
| P1 | Simulation | Expose configurable assignment iteration count and convergence tolerance. | Make assignment accuracy/runtime trade-offs explicit. |
| P1 | Simulation | Report assignment convergence indicators such as relative flow change. | Make fixed-iteration MSA quality observable. |
| P1 | Input validation | Add a validation-only CLI mode that checks scenarios without running simulation. | Faster authoring feedback and CI scenario validation. |
| P1 | Data engineering | Produce row, column, and source-file context in CSV validation errors. | Reduce scenario debugging time. |
| P1 | Reporting | Publish a formal JSON Schema for the versioned report contract. | Enable independent report consumers and compatibility tests. |
| P1 | Reliability | Add parser fuzz tests and malformed-CSV property tests. | Improve resilience to untrusted or corrupted scenario files. |
| P2 | Simulation | Model junction capacity and queue formation. | Represent intersection bottlenecks beyond fixed turn penalties. |
| P2 | Simulation | Add queue spillback and within-hour traffic dynamics. | Improve realism for congested urban corridors. |
| P2 | Simulation | Add multiple vehicle classes and class-specific travel costs. | Represent heterogeneous road users. |
| P2 | Simulation | Add mode choice and multimodal network assignment. | Expand beyond private road traffic. |
| P2 | Scenario modelling | Support recurring and compound disruption schedules. | Represent realistic incident and infrastructure calendars. |
| P2 | Analytics | Add scenario ensembles and uncertainty ranges. | Expose sensitivity instead of presenting one deterministic output as a forecast. |
| P2 | Calibration | Add observed-count import and fit diagnostics. | Provide a controlled path toward calibrated planning studies. |
| P2 | GIS interoperability | Add GeoJSON road/zone import and export. | Connect scenario models to common spatial workflows. |
| P2 | GIS interoperability | Add CRS validation and coordinate metadata. | Prevent invalid spatial overlays and distance calculations. |
| P2 | Performance | Add repeatable benchmarks for parsing, routing, assignment, and reporting. | Detect runtime and memory regressions. |
| P2 | Performance | Profile route-search caching and adjacency/index construction. | Reduce repeated work in large OD workloads. |
| P2 | Analytics | Add batch scenario comparison and machine-readable deltas. | Compare interventions and disruptions consistently. |
| P2 | Experiment management | Add deterministic run metadata, input hashes, and parameter provenance. | Make planning runs reproducible and auditable. |
| P3 | API development | Add an optional local HTTP service around the existing engine library. | Integrate ICARUS with external planning tools without replacing the C++ core. |
| P2 | Frontend engineering | Extend the local report explorer with a scenario comparison workspace and accessible chart/graph interactions. | Make result interpretation and scenario comparison more effective. |
| P3 | Frontend engineering | Build a map-based scenario editor after adding GeoJSON coordinates and CRS validation. | Make scenario construction and spatial result interpretation accessible. |
| P3 | Database engineering | Evaluate optional SQLite scenario/run storage after file-based workflows have stable contracts. | Add experiment history without imposing a server database. |
| P3 | Security | Add CodeQL/static-analysis workflow and documented input resource limits. | Improve code and input-surface assurance. |
| P3 | DevOps | Add reproducible release packaging, checksums, and signed release artifacts. | Improve distribution and verification. |

## Delivery sequence

1. **Foundation:** complete cross-platform CI, formalize JSON output, improve CSV diagnostics, and add validation-only execution.
2. **Network intelligence:** add turn-aware reachability, event-aware closure impact, scenario-specific criticality and comparison reports.
3. **Simulation fidelity:** make assignment convergence configurable and add junction capacity, queues, and vehicle classes behind explicit model settings.
4. **Spatial interoperability:** introduce GeoJSON with coordinate reference system checks and round-trip tests.
5. **Integration:** add deterministic run provenance first, then optional API and frontend layers without replacing the C++ engine.
6. **Release engineering:** establish performance baselines, security analysis, reproducible packages, and complete platform verification.

## Guardrails

- Keep the C++17 engine as the canonical simulation runtime unless benchmark evidence justifies a change.
- Preserve legacy link-demand behavior and additive JSON compatibility.
- Label deterministic planning outputs clearly; do not present them as live measurements or calibrated forecasts.
- Do not introduce mandatory databases, cloud services, map providers, or paid dependencies without a concrete requirement.
- Gate new simulation models with explicit assumptions, input validation, tests, and documented limitations.
