# ICARUS progress

## Current state

ICARUS 1.4.0 network topology and local dashboard milestones are pushed to the development branch.

- Development branch: feat/network-topology-criticality-analysis
- Base main commit: 31f342a337783f59d184c1256d7f91018f4f24f5
- Topology implementation commit: b60257dbdb46471a46b928bbe44555587c2b9504
- Topology documentation commit: e89bcd58998b3d7ceaa6d057e6e93368eba18f67
- Dashboard foundation commit: 11085a8537473d47ad9cb3e49e145fe0c207f0c5
- Dashboard interaction commit: d3a8adf638a818b4bf9736f1374bfcf6c8f4eaf4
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
- Responsive local browser dashboard consumes the existing JSON report contract without a backend.
- Dashboard provides step playback, metric trend charts, a directed schematic network view, topology summary, road search/status filters, theme switching, and filtered CSV export.
- The browser-side report parser validates engine identity, schema version, simulation steps, road identifiers, and topology fields.

## Verification

- Focused topology tests were compiled and executed locally with GCC 14.2.0, C++17, warnings enabled, AddressSanitizer, and UndefinedBehaviorSanitizer. All topology tests passed, including a 20,000-zone chain.
- A JSON smoke harness was parsed successfully with Python's json module and verified bridge-road output.
- GitHub Actions run 52444017734 completed successfully on Ubuntu, Windows, and macOS for the topology milestone.
- Full browser dashboard module tests are being added to the GitHub Actions matrix in the next commit; their result is pending.
- The dashboard itself is static browser code. No third-party JavaScript runtime packages are used.
- Dashboard visual regression and assistive-technology checks have not yet been run.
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
- The network drawing is a schematic based on road endpoints, not a georeferenced map; it limits visible output to 64 zones and 180 links.
- The dashboard supports schema version 1, a maximum 25 MB input file, and up to 10,000 simulation steps.
- ICARUS remains a deterministic local planning model, not a live city digital twin or calibrated traffic forecast.

## Remaining work

- Add and pass automated browser dashboard module tests on all three CI platforms.
- Perform browser-level and accessibility testing on representative reports and small screens.
- Add scenario comparison and event-aware network disruption impact metrics.
- Add GeoJSON and CRS-aware spatial support before any geographic map view.
- Repeat the documented clean-clone build when network access is available.
- Create a release tag only when tag-capable GitHub write access is available.
- Continue with the prioritized opportunities in docs/development-roadmap.md.
