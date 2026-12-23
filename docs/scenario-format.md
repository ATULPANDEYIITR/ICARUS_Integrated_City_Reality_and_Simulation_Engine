# Scenario input format

Required UTF-8 CSV files: zones.csv, roads.csv, events.csv. Optional: demand_profile.csv, od_demand.csv, turn_restrictions.csv. Headers are case-sensitive and may appear in any order.

## zones.csv

| Column | Rules |
|---|---|
| id | Required, unique zone ID. |
| name | Required zone name. |
| population | Integer 0 to 1,000,000,000. |
| service_capacity | Integer 0 to 1,000,000,000. |
| baseline_risk | Finite number 0 to 1. |

## roads.csv

| Column | Rules |
|---|---|
| id | Required, unique road ID. |
| from_zone / to_zone | Different declared zone IDs. Link direction is from to to. |
| capacity_vehicles | Positive, at most 1,000,000,000 per hour. |
| free_flow_minutes | Positive, at most 1,000,000 minutes. |
| baseline_demand | Legacy-mode link demand, 0 to 1,000,000,000. |

## events.csv

| Column | Rules |
|---|---|
| id | Required, unique event ID. |
| road_id | Existing road ID. |
| start_step / end_step | Non-negative start-inclusive and end-exclusive interval; end must exceed start. |
| capacity_factor | 0 to 1; zero closes the road. |
| description | Required text. |

Overlapping event capacity factors are multiplied.

## demand_profile.csv

Exactly 24 rows are required, with hours 0 through 23 exactly once and finite multipliers from 0 to 10. If absent, the built-in profile is used.

## od_demand.csv

When non-empty, enables directed OD network assignment. Up to 10,000 rows are supported.

| Column | Rules |
|---|---|
| id | Required, unique demand record ID. |
| origin_zone / destination_zone | Different declared zone IDs. |
| trips_per_hour | Finite value 0 to 1,000,000,000 before hourly scaling. |

Example:

~~~csv
id,origin_zone,destination_zone,trips_per_hour
OD_AC,A,C,300
OD_AB,A,B,120
OD_BC,B,C,100
~~~

If no directed path is available, trips are counted as unserved. Omit the file or leave it header-only for legacy link-demand mode.

## turn_restrictions.csv

Optional ordered road-to-road movements. Up to 50,000 rows are supported.

| Column | Rules |
|---|---|
| id | Required, unique turn rule ID. |
| from_road_id | Existing directed road that enters the junction. |
| to_road_id | Existing directed road that leaves the same junction. |
| penalty_minutes | Finite delay from 0 to 1,000,000 minutes. |
| prohibited | Lowercase true or false. A prohibited turn must use a zero penalty. |

The first road's to_zone must equal the second road's from_zone. Each ordered road pair can appear once. A prohibited turn cannot be used by OD path search. An allowed turn adds its fixed penalty to route time. If the file is absent or header-only, no turn restrictions apply.

Example:

~~~csv
id,from_road_id,to_road_id,penalty_minutes,prohibited
TURN_AB_BC,R_AB,R_BC,2.0,false
TURN_BD_DC,R_BD,R_DC,0,true
~~~

Turn rules are applied only in OD assignment mode. They do not alter legacy independent road-link demand.
