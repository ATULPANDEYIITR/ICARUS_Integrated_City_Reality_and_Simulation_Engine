# Scenario input format

A scenario directory contains three required UTF-8 CSV files and one optional file. Headers are required and may appear in any order. Column names are case-sensitive. Every data row must have the same number of fields as the header.

## `zones.csv`

| Column | Type | Rules |
| --- | --- | --- |
| `id` | string | Required, unique zone identifier. |
| `name` | string | Required display name. |
| `population` | integer | 0 to 1,000,000,000. |
| `service_capacity` | integer | 0 to 1,000,000,000 people per hour. |
| `baseline_risk` | number | Finite value from 0 to 1. |

At least one zone is required.

## `roads.csv`

| Column | Type | Rules |
| --- | --- | --- |
| `id` | string | Required, unique road identifier. |
| `from_zone` | string | Must reference a declared zone. |
| `to_zone` | string | Must reference a different declared zone. |
| `capacity_vehicles` | number | Greater than 0 and at most 1,000,000,000 vehicles/hour. |
| `free_flow_minutes` | number | Greater than 0 and at most 1,000,000 minutes. |
| `baseline_demand` | number | 0 to 1,000,000,000 vehicles/hour. |

At least one road is required.

## `events.csv`

| Column | Type | Rules |
| --- | --- | --- |
| `id` | string | Required, unique event identifier. |
| `road_id` | string | Must reference a declared road. |
| `start_step` | integer | Non-negative, inclusive first step. |
| `end_step` | integer | Greater than `start_step`, exclusive final step. |
| `capacity_factor` | number | 0 to 1; zero closes the road. |
| `description` | string | Required event description. |

An empty event list is represented by a header-only `events.csv` file. If multiple events affect a road in the same step, their capacity factors are multiplied.

## Optional `demand_profile.csv`

This file overrides the built-in hourly demand curve. It must contain exactly 24 rows, one for each hour of the day.

| Column | Type | Rules |
| --- | --- | --- |
| `hour` | integer | Exactly one row for each hour from 0 through 23. |
| `multiplier` | number | Finite value from 0 to 10. Multiplies each road's baseline demand for that hour. |

Example:

```csv
hour,multiplier
0,0.65
1,0.65
2,0.65
3,0.65
4,0.65
5,0.65
6,0.95
7,1.35
8,1.35
9,1.35
10,0.95
11,0.95
12,0.95
13,0.95
14,0.95
15,0.95
16,1.45
17,1.45
18,1.45
19,0.95
20,0.95
21,0.95
22,0.80
23,0.80
```

If the file is absent, the built-in demand profile is preserved for compatibility. The JSON report records whether the profile came from the built-in defaults or the scenario CSV file.

## CSV rules

- Commas, quotes, and escaped quotes (`""`) inside a cell must use standard CSV double quoting.
- Multiline quoted cells are not supported.
- Empty required values, duplicate identifiers, invalid numeric values, duplicate or missing demand-profile hours, and unknown references fail scenario loading with a file-specific error.
- Do not place secrets or personal data in scenario files.
