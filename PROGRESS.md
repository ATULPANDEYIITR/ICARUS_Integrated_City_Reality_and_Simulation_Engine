# ICARUS progress

## Current status

ICARUS 1.1.0 is pushed to main at commit 6d06cfeeaa72d093352929494fae7d84731d9011. The 1.1.0 hosted workflow run is active: Ubuntu and Windows build/test jobs passed; macOS remains queued.

## Repository safety

- Repository access and admin/push permission verified.
- Original commit 90eb4c71f72e24056f402497f3553e9bf5a40bae preserved on backup-before-agent.
- No branch protection was enabled on main during the original assessment.
- Backup-before-agent is a backup branch, not a tag.

## Completed implementation

- Dependency-free C++17 urban scenario engine.
- Strict CSV loading and validation for zones, roads, and scheduled events.
- Optional demand_profile.csv with 24 unique hourly multipliers, range-checked from 0 to 10.
- Built-in hourly profile retained as the fallback when the optional CSV file is absent.
- Deterministic road-demand, disruption, travel-time, congestion, and service-coverage calculations.
- Per-road capacity factor and disrupted/closed status.
- Network capacity availability, maximum open-road utilization, disrupted-road count, and unserved-demand share.
- In-memory scenario validation for zones, roads, disruption references/intervals/factors, and demand multipliers.
- Versioned JSON output with profile provenance.
- CLI, sample scenario, CMake build, CTest tests, CI matrix, README, changelog, architecture guide, scenario format, plan, and progress log.

## Verification

- 1.0 implementation/documentation commit CI run 51227412338 passed on Ubuntu, Windows, and macOS.
- 1.1 refinement CI run 51228908633: Ubuntu passed configure, build, and tests; Windows passed configure, build, and tests; macOS was queued at the latest status check.
- Previous local checks on the 1.0 implementation included GCC, Clang, AddressSanitizer, UndefinedBehaviorSanitizer, JSON report parsing, invalid CLI handling, report replacement, and scenario-file overwrite protection.
- The 1.1.0 code could not be freshly cloned in this environment because github.com DNS resolution fails. The connected GitHub API was used to inspect source and push commits; hosted CI is verifying the updated source.

## Current model limits

- The engine does not reroute traffic when roads are congested or closed.
- Unserved demand means baseline demand assigned to fully closed road links; queues are not modeled.
- Network capacity availability is link-weighted capacity availability, not end-to-end maximum flow.
- The model does not connect to live traffic feeds, GIS layers, telemetry, or dispatch systems.

## Remaining limitations

- macOS CI for commit 6d06cfeeaa72d093352929494fae7d84731d9011 remains queued.
- A fresh network clone and literal README-only install/build/test could not be executed here.
- A release tag could not be created because the available GitHub operations do not expose tag or release creation.
- ICARUS is a local CLI; there is no hosted web deployment or live URL.
