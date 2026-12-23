# ICARUS progress

## Current status

The engine, project documentation, and CI workflow are pushed directly to main. The latest confirmed main commit before this progress refresh was 94d3e60ccd2d9680c1ac329fea86487eccb47612. The original state is preserved on backup-before-agent.

## Completed

- Verified repository access and admin/push permission on main.
- Preserved the exact initial commit 90eb4c71f72e24056f402497f3553e9bf5a40bae on the backup-before-agent branch.
- Confirmed the initial repository had five root files, two commits, no issues, no pull requests, no CI runs, and no branch protection.
- Ran the original CMake build, C++ executable, and Python starter successfully in a local reconstructed baseline.
- Implemented CSV scenario loading and validation for zones, roads, and scheduled disruptions.
- Implemented deterministic hourly road demand, disruption-aware capacity, road utilization, travel-time estimation, closed-road handling, and service-coverage metrics.
- Added versioned JSON report output, CLI options, argument validation, and safeguards against overwriting scenario input files.
- Added sample scenario data, unit and CLI smoke tests, cross-platform GitHub Actions CI, architecture and schema documentation, README, changelog, plan, and environment template.
- Removed the duplicate initialization-only root C++ and Python starter programs; src/main.cpp is the sole CLI entry point.
- Pushed 06ae91071a0f1adf2a3698bef53a2376f1ca3a34 (feat: implement deterministic urban simulation engine) to main.
- Pushed 861e7210319e81c6b651339154ecece2cf2c2623 (docs: document ICARUS workflows and scenario formats) to main.
- Pushed 94d3e60ccd2d9680c1ac329fea86487eccb47612 (docs: record repository verification and remaining blockers) to main.
- Verified main points to the latest pushed state and backup-before-agent still points to the initial commit.

## Local verification

- Baseline: CMake configure/build, original C++ executable, and Python starter ran successfully.
- GCC 14.2 / CMake 3.31: configure and build passed; both CTest tests passed.
- Clang 17: configure and build passed with no compiler warnings; both CTest tests passed.
- GCC AddressSanitizer and UndefinedBehaviorSanitizer build: both CTest tests passed.
- End-to-end 24-hour report parsed successfully as JSON and showed the scheduled capacity reduction.
- Invalid CLI arguments returned exit code 2.
- An output path targeting a scenario CSV was rejected.
- Existing report replacement was verified.
- git diff --check passed and the repository-file scan found no common secret patterns.

## Hosted CI

- Run 51227412338 on commit 861e7210319e81c6b651339154ecece2cf2c2623 completed successfully on Ubuntu, Windows, and macOS. Configure, build, and tests all passed on all three platforms.
- Run 51227569327 on commit 94d3e60ccd2d9680c1ac329fea86487eccb47612 was in progress at the last check. Ubuntu and Windows jobs had passed; macOS was queued. This run was triggered by a progress/plan-only update after the complete three-platform success.

## Decisions and limitations

- C++17 is the canonical runtime; the Python starter was removed because it duplicated initialization output and did not implement a distinct feature.
- Keep the engine deterministic, local, and free of third-party runtime dependencies.
- The execution environment could not resolve github.com, so a true fresh clone was unavailable. The working tree was assembled from files retrieved through the authenticated GitHub connection and tested locally.
- The GitHub connection exposes branch, blob, tree, commit, and file operations but no tag or release creation operation. backup-before-agent is a branch backup, not a tag.
- ICARUS is a local CLI application; no hosted web deployment is applicable and no deployment configuration or paid service was introduced.

## Remaining work

- Repeat the fresh-clone workflow when an execution environment with GitHub network access is available.
- Create a release tag only when a tag-capable GitHub write operation is available.
- Recheck the queued macOS job for the final progress-only commit if hosted status becomes available.
