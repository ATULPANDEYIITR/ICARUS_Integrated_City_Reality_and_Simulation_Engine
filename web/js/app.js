import { aggregateStep, formatNumber, formatPercent, validateReport } from "./report.js";

const elements = {
  input: document.getElementById("report-input"),
  importButton: document.getElementById("import-button"),
  emptyImport: document.getElementById("empty-import-button"),
  emptyState: document.getElementById("empty-state"),
  dashboard: document.getElementById("dashboard"),
  themeToggle: document.getElementById("theme-toggle"),
  toast: document.getElementById("toast"),
  scenario: document.getElementById("scenario-name"),
  steps: document.getElementById("report-steps"),
  mode: document.getElementById("demand-mode"),
  demand: document.getElementById("metric-demand"),
  demandCaption: document.getElementById("metric-demand-caption"),
  served: document.getElementById("metric-served"),
  servedCaption: document.getElementById("metric-served-caption"),
  time: document.getElementById("metric-time"),
  capacity: document.getElementById("metric-capacity"),
  capacityCaption: document.getElementById("metric-capacity-caption"),
  zones: document.getElementById("topology-zones"),
  roads: document.getElementById("topology-roads"),
  components: document.getElementById("topology-components"),
  bridges: document.getElementById("topology-bridges"),
  articulations: document.getElementById("topology-articulations"),
  roadBody: document.getElementById("road-table-body"),
  roadCount: document.getElementById("road-count"),
  stepSlider: document.getElementById("step-slider"),
  stepHour: document.getElementById("step-hour"),
  stepIndex: document.getElementById("step-index"),
  timelineMid: document.getElementById("timeline-mid"),
  trendRange: document.getElementById("trend-range")
};

let report = null;
let toastTimer = null;

function showToast(message, isError = false) {
  elements.toast.textContent = message;
  elements.toast.style.borderColor = isError ? "rgba(255,117,139,.55)" : "";
  elements.toast.classList.add("visible");
  window.clearTimeout(toastTimer);
  toastTimer = window.setTimeout(() => elements.toast.classList.remove("visible"), 3200);
}

function renderStep(step) {
  const metrics = aggregateStep(step);
  elements.demand.textContent = formatNumber(metrics.demand);
  elements.demandCaption.textContent = report.steps[0].metrics.od_assignment_enabled ? "Requested OD trips in this hour" : "Road-link demand in this hour";
  elements.served.textContent = formatNumber(metrics.served);
  const servedRate = metrics.demand > 0 && metrics.served !== null ? metrics.served / metrics.demand : null;
  elements.servedCaption.textContent = servedRate === null ? "No demand recorded" : formatPercent(servedRate) + " of demand";
  elements.time.textContent = metrics.travelTime === null ? "—" : formatNumber(metrics.travelTime, 1) + " min";
  elements.capacity.textContent = formatPercent(metrics.capacity);
  elements.capacityCaption.textContent = metrics.congestedRoads + " congested · " + metrics.disruptedRoads + " disrupted";

  const roads = step.roads.slice().sort((a, b) => (b.utilization ?? -1) - (a.utilization ?? -1));
  elements.roadBody.replaceChildren();
  if (roads.length === 0) {
    const row = document.createElement("tr");
    const cell = document.createElement("td");
    cell.colSpan = 6;
    cell.className = "table-empty";
    cell.textContent = "No road records in this simulation step.";
    row.append(cell);
    elements.roadBody.append(row);
  } else {
    roads.slice(0, 20).forEach(road => {
      const row = document.createElement("tr");
      const values = [
        road.id,
        road.from_zone + " → " + road.to_zone,
        formatNumber(road.demand_vehicles),
        road.utilization === null ? "Closed" : formatPercent(road.utilization),
        finiteNumber(road.travel_time_minutes) ? formatNumber(road.travel_time_minutes, 1) + " min" : "—",
        road.closed ? "CLOSED" : road.disrupted ? "DISRUPTED" : road.utilization > 1 ? "CONGESTED" : "OPEN"
      ];
      values.forEach((value, index) => {
        const cell = document.createElement("td");
        cell.textContent = value;
        if (index === 0) cell.style.color = "#55d8ee";
        if (index === 5) cell.style.color = road.closed ? "#ff758b" : road.disrupted ? "#ffb36b" : road.utilization > 1 ? "#ffb36b" : "#c5f36b";
        row.append(cell);
      });
      elements.roadBody.append(row);
    });
  }
  elements.roadCount.textContent = roads.length + " road records · showing " + Math.min(roads.length, 20);
  elements.stepHour.textContent = String(step.hour).padStart(2, "0") + ":00";
  elements.stepIndex.textContent = "STEP " + (step.step + 1) + " / " + report.steps.length;
}

function loadReport(parsed, filename) {
  const checked = validateReport(parsed);
  report = checked;
  elements.scenario.textContent = checked.scenario || filename || "ICARUS scenario";
  elements.steps.textContent = checked.steps.length + " simulation steps";
  elements.mode.textContent = checked.od_assignment_enabled ? "OD ASSIGNMENT" : "LINK DEMAND";
  const topology = checked.network_topology;
  elements.zones.textContent = topology ? formatNumber(topology.zone_count) : "—";
  elements.roads.textContent = topology ? formatNumber(topology.road_count) : formatNumber(checked.steps[0].roads.length);
  elements.components.textContent = topology ? formatNumber(topology.weakly_connected_components) : "—";
  elements.bridges.textContent = "Bridge roads: " + (topology ? formatNumber(topology.bridge_road_count) : "not available");
  elements.articulations.textContent = "Critical junctions: " + (topology ? formatNumber(topology.articulation_zone_count) : "not available");
  elements.stepSlider.min = "0";
  elements.stepSlider.max = String(checked.steps.length - 1);
  elements.stepSlider.value = String(checked.steps.length - 1);
  elements.stepSlider.disabled = false;
  elements.timelineMid.textContent = checked.steps.length + " STEPS";
  elements.trendRange.textContent = checked.steps.length + " DATA POINTS";
  elements.emptyState.classList.add("hidden");
  elements.dashboard.classList.remove("hidden");
  renderStep(checked.steps[checked.steps.length - 1]);
  showToast("Report loaded locally. " + checked.steps.length + " simulation steps available.");
}

async function importFile(file) {
  if (!file) return;
  if (!file.name.toLowerCase().endsWith(".json") && file.type !== "application/json") {
    showToast("Choose an ICARUS JSON report (.json).", true);
    return;
  }
  try {
    const text = await file.text();
    loadReport(JSON.parse(text), file.name);
  } catch (error) {
    showToast(error instanceof SyntaxError ? "The selected file is not valid JSON." : error.message, true);
  } finally {
    elements.input.value = "";
  }
}

elements.importButton.addEventListener("click", () => elements.input.click());
elements.emptyImport.addEventListener("click", () => elements.input.click());
elements.input.addEventListener("change", event => importFile(event.target.files[0]));
elements.stepSlider.addEventListener("input", event => {
  if (report) renderStep(report.steps[Number(event.target.value)]);
});
elements.themeToggle.addEventListener("click", () => {
  document.body.classList.toggle("light-theme");
  const light = document.body.classList.contains("light-theme");
  elements.themeToggle.setAttribute("aria-label", light ? "Switch to dark theme" : "Switch to light theme");
  elements.themeToggle.textContent = light ? "☼" : "◐";
});

function finiteNumber(value) {
  return typeof value === "number" && Number.isFinite(value);
}
