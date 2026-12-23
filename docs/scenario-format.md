# Scenario input format

A scenario directory contains three UTF-8 CSV files. Headers are required and may appear in any order. Column names are case-sensitive. Every data row must have the same number of fields as the header.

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

## CSV rules

- Commas, quotes, and escaped quotes (`""`) inside a cell must use standard CSV double quoting.
- Multiline quoted cells are not supported.
- Empty required values, duplicate identifiers, invalid numeric values, and unknown references fail scenario loading with a file-specific error.
- Do not place secrets or personal data in scenario files.
