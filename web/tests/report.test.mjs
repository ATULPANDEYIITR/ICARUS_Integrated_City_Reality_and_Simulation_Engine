import test from "node:test";
import assert from "node:assert/strict";

import {
  aggregateStep,
  escapeCsv,
  formatNumber,
  formatPercent,
  roadStatus,
  roadsToCsv,
  validateReport
} from "../js/report.js";

function makeReport() {
  return {
    engine: "ICARUS",
    schema_version: 1,
    scenario: "test-scenario",
    od_assignment_enabled: true,
    network_topology: {
      zone_count: 3,
      road_count: 2,
      weakly_connected_components: 1,
      strongly_connected_components: 3,
      isolated_zones: 0,
      bridge_road_count: 1,
      articulation_zone_count: 1,
      bridge_road_ids: ["R-2"],
      articulation_zone_ids: ["B"]
    },
    steps: [{
      step: 0,
      hour: 8,
      population: 1000,
      metrics: {
        od_assignment_enabled: true,
        total_od_trips: 120,
        served_od_trips: 110,
        unserved_od_trips: 10,
        demand_weighted_travel_time_minutes: 14.25,
        network_capacity_availability: 0.82,
        unserved_demand_share: 0.0833,
        congested_roads: 1,
        disrupted_roads: 1,
        closed_roads: 0,
        total_demand_vehicles: 120,
        unserved_demand_vehicles: 10
      },
      roads: [
        {
          id: "R-1", from_zone: "A", to_zone: "B", demand_vehicles: 90,
          utilization: 1.2, travel_time_minutes: 12.5, effective_capacity_vehicles: 75,
          capacity_factor: 1, disrupted: false, closed: false
        },
        {
          id: "R-2", from_zone: "B", to_zone: "C", demand_vehicles: 20,
          utilization: 0.6, travel_time_minutes: 8, effective_capacity_vehicles: 40,
          capacity_factor: 0.5, disrupted: true, closed: false
        },
        {
          id: "R-3", from_zone: "C", to_zone: "A", demand_vehicles: 0,
          utilization: null, travel_time_minutes: 25, effective_capacity_vehicles: 0,
          capacity_factor: 0, disrupted: true, closed: true
        }
      ]
    }]
  };
}

test("validates an ICARUS version 1 report", () => {
  const report = makeReport();
  assert.equal(validateReport(report), report);
});

test("rejects non-ICARUS input", () => {
  assert.throws(() => validateReport({ engine: "OTHER", schema_version: 1, steps: [] }), /ICARUS/);
});

test("rejects unsupported schemas", () => {
  const report = makeReport();
  report.schema_version = 2;
  assert.throws(() => validateReport(report), /schema v1/);
});

test("rejects reports without simulation steps", () => {
  const report = makeReport();
  report.steps = [];
  assert.throws(() => validateReport(report), /between 1 and/);
});

test("rejects invalid hour metadata", () => {
  const report = makeReport();
  report.steps[0].hour = 24;
  assert.throws(() => validateReport(report), /hour metadata/);
});

test("rejects malformed road identifiers", () => {
  const report = makeReport();
  report.steps[0].roads[0].id = null;
  assert.throws(() => validateReport(report), /invalid identifiers/);
});

test("rejects malformed topology counts", () => {
  const report = makeReport();
  report.network_topology.road_count = -2;
  assert.throws(() => validateReport(report), /road_count/);
});

test("aggregates OD served trips and capacity for the selected step", () => {
  const summary = aggregateStep(makeReport().steps[0]);
  assert.equal(summary.demand, 120);
  assert.equal(summary.served, 110);
  assert.equal(summary.travelTime, 14.25);
  assert.equal(summary.capacity, 0.82);
});

test("aggregates legacy link demand without OD fields", () => {
  const summary = aggregateStep({
    metrics: {
      od_assignment_enabled: false,
      total_demand_vehicles: 100,
      unserved_demand_vehicles: 15,
      demand_weighted_travel_time_minutes: 9
    }
  });
  assert.equal(summary.demand, 100);
  assert.equal(summary.served, 85);
});

test("classifies roads using closure, disruption and congestion precedence", () => {
  const roads = makeReport().steps[0].roads;
  assert.equal(roadStatus(roads[0]), "congested");
  assert.equal(roadStatus(roads[1]), "disrupted");
  assert.equal(roadStatus(roads[2]), "closed");
  assert.equal(roadStatus({ utilization: 0.4, closed: false, disrupted: false }), "open");
});

test("formats dashboard metrics without leaking non-finite numbers", () => {
  assert.equal(formatPercent(0.82), "82%");
  assert.equal(formatNumber(Number.NaN), "—");
});

test("escapes CSV values containing commas and quotes", () => {
  assert.equal(escapeCsv('Zone, "North"'), '"Zone, ""North"""');
});

test("exports road records with a stable header and escaped identifiers", () => {
  const csv = roadsToCsv([{
    id: 'R,"X', from_zone: "A", to_zone: "B",
    demand_vehicles: 7, utilization: 0.5, travel_time_minutes: 4.2,
    effective_capacity_vehicles: 14, capacity_factor: 1,
    disrupted: false, closed: false
  }]);
  assert.match(csv, /^"road_id","from_zone","to_zone"/);
  assert.match(csv, /"R,""X"/);
  assert.match(csv, /"false","false"/);
});
