import { aggregateStep, finiteNumber, formatNumber, formatPercent, roadStatus, roadsToCsv, validateReport } from "./report.js";
import { renderNetworkGraph, renderTrendChart } from "./visualizations.js";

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
  network: document.getElementById("network-preview"),
  networkCaption: document.getElementById("network-caption"),
  trend: document.getElementById("trend-chart"),
  chartLegend: document.getElementById("chart-legend"),
  chartMetric: document.getElementById("chart-metric"),
  trendRange: document.getElementById("trend-range"),
  roadBody: document.getElementById("road-table-body"),
  roadCount: document.getElementById("road-count"),
  roadSearch: document.getElementById("road-search"),
  roadFilter: document.getElementById("road-filter"),
  exportRoads: document.getElementById("export-roads"),
  stepSlider: document.getElementById("step-slider"),
  stepHour: document.getElementById("step-hour"),
  stepIndex: document.getElementById("step-index"),
  timelineMid: document.getElementById("timeline-mid"),
  playToggle: document.getElementById("play-toggle")
};

let report = null;
let activeIndex = 0;
let toastTimer = null;
let playbackTimer = null;

function showToast(message, isError = false) {
  elements.toast.textContent = message;
  elements.toast.style.borderColor = isError ? "rgba(255,117,139,.55)" : "rgba(85,216,238,.35)";
  elements.toast.classList.add("visible");
  window.clearTimeout(toastTimer);
  toastTimer = window.setTimeout(() => elements.toast.classList.remove("visible"), 3200);
}

function filteredRoads(roads) {
  const query = elements.roadSearch.value.trim().toLowerCase();
  const status = elements.roadFilter.value;
  return roads.filter(road => {
    const matchesQuery = !query || [road.id, road.from_zone, road.to_zone]
      .some(value => value.toLowerCase().includes(query));
    return matchesQuery && (status === "all" || roadStatus(road) === status);
  }).sort((a, b) => {
    const utilizationA = finiteNumber(a.utilization) ? a.utilization : -1;
    const utilizationB = finiteNumber(b.utilization) ? b.utilization : -1;
    return utilizationB - utilizationA;
  });
}

function renderRoadTable(roads) {
  const visible = filteredRoads(roads);
  elements.roadBody.replaceChildren();
  if (visible.length === 0) {
    const row = document.createElement("tr");
    const cell = document.createElement("td");
    cell.colSpan = 6;
    cell.className = "table-empty";
    cell.textContent = roads.length ? "No roads match the current filters." : "No road records in this simulation step.";
    row.append(cell);
    elements.roadBody.append(row);
  } else {
    visible.slice(0, 100).forEach(road => {
      const row = document.createElement("tr");
      row.className = "road-row";
      const values = [
        road.id,
        road.from_zone + " → " + road.to_zone,
        formatNumber(road.demand_vehicles),
        road.utilization === null ? "Closed" : formatPercent(road.utilization),
        finiteNumber(road.travel_time_minutes) ? formatNumber(road.travel_time_minutes, 1) + " min" : "—"
      ];
      values.forEach((value, index) => {
        const cell = document.createElement("td");
        cell.textContent = value;
        if (index === 0) cell.className = "road-id";
        row.append(cell);
      });
      const statusCell = document.createElement("td");
      const badge = document.createElement("span");
      const status = roadStatus(road);
      badge.className = "road-status " + status;
      badge.textContent = status.toUpperCase();
      statusCell.append(badge);
      row.append(statusCell);
      elements.roadBody.append(row);
    });
  }
  elements.roadCount.textContent = visible.length + " matching road records · showing " + Math.min(visible.length, 100);
  return visible;
}

function renderStep(step, index) {
  activeIndex = index;
  const metrics = aggregateStep(step);
  elements.demand.textContent = formatNumber(metrics.demand);
  elements.demandCaption.textContent = step.metrics.od_assignment_enabled === true
    ? "Requested OD trips in this hour"
    : "Road-link demand in this hour";
  elements.served.textContent = formatNumber(metrics.served);
  const servedRate = metrics.demand > 0 && metrics.served !== null ? metrics.served / metrics.demand : null;
  elements.servedCaption.textContent = servedRate === null ? "No demand recorded" : formatPercent(servedRate) + " of demand";
  elements.time.textContent = metrics.travelTime === null ? "—" : formatNumber(metrics.travelTime, 1) + " min";
  elements.capacity.textContent = formatPercent(metrics.capacity);
  elements.capacityCaption.textContent = metrics.congestedRoads + " congested · " + metrics.disruptedRoads + " disrupted";
  renderRoadTable(step.roads);
  renderTrendChart(elements.trend, elements.chartLegend, report, elements.chartMetric.value, index);
  renderNetworkGraph(elements.network, elements.networkCaption, report, step);
  elements.stepSlider.value = String(index);
  elements.stepHour.textContent = String(step.hour).padStart(2, "0") + ":00";
  elements.stepIndex.textContent = "STEP " + (step.step + 1) + " / " + report.steps.length;
}

function loadReport(parsed, filename) {
  const checked = validateReport(parsed);
  stopPlayback();
  report = checked;
  activeIndex = checked.steps.length - 1;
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
  elements.stepSlider.value = String(activeIndex);
  elements.stepSlider.disabled = false;
  elements.timelineMid.textContent = checked.steps.length + " STEPS";
  elements.trendRange.textContent = checked.steps.length + " DATA POINTS";
  elements.roadSearch.disabled = false;
  elements.roadFilter.disabled = false;
  elements.exportRoads.disabled = false;
  elements.playToggle.disabled = checked.steps.length < 2;
  elements.emptyState.classList.add("hidden");
  elements.dashboard.classList.remove("hidden");
  renderStep(checked.steps[activeIndex], activeIndex);
  showToast("Report loaded locally. " + checked.steps.length + " simulation steps available.");
}

async function importFile(file) {
  if (!file) return;
  if (!file.name.toLowerCase().endsWith(".json") && file.type !== "application/json") {
    showToast("Choose an ICARUS JSON report (.json).", true);
    return;
  }
  if (file.size > 25 * 1024 * 1024) {
    showToast("This report exceeds the 25 MB local import limit.", true);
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

function stopPlayback() {
  if (playbackTimer !== null) {
    window.clearInterval(playbackTimer);
    playbackTimer = null;
  }
  elements.playToggle.textContent = "▶ Play";
  elements.playToggle.setAttribute("aria-label", "Play simulation steps");
}

function togglePlayback() {
  if (!report || report.steps.length < 2) return;
  if (playbackTimer !== null) {
    stopPlayback();
    return;
  }
  if (activeIndex >= report.steps.length - 1) {
    renderStep(report.steps[0], 0);
  }
  elements.playToggle.textContent = "Ⅱ Pause";
  elements.playToggle.setAttribute("aria-label", "Pause simulation steps");
  playbackTimer = window.setInterval(() => {
    if (!report) return stopPlayback();
    const next = activeIndex + 1;
    if (next >= report.steps.length) {
      stopPlayback();
      return;
    }
    renderStep(report.steps[next], next);
    if (next === report.steps.length - 1) stopPlayback();
  }, 1100);
}

function exportRoads() {
  if (!report) return;
  const roads = filteredRoads(report.steps[activeIndex].roads);
  const blob = new Blob(["\uFEFF", roadsToCsv(roads)], { type: "text/csv;charset=utf-8" });
  const url = URL.createObjectURL(blob);
  const anchor = document.createElement("a");
  anchor.href = url;
  anchor.download = "icarus-roads-step-" + (activeIndex + 1) + ".csv";
  document.body.append(anchor);
  anchor.click();
  anchor.remove();
  window.setTimeout(() => URL.revokeObjectURL(url), 1000);
  showToast("Exported " + roads.length + " filtered road records.");
}

elements.importButton.addEventListener("click", () => elements.input.click());
elements.emptyImport.addEventListener("click", () => elements.input.click());
elements.input.addEventListener("change", event => importFile(event.target.files[0]));
elements.stepSlider.addEventListener("input", event => {
  stopPlayback();
  if (report) renderStep(report.steps[Number(event.target.value)], Number(event.target.value));
});
elements.chartMetric.addEventListener("change", () => {
  if (report) renderTrendChart(elements.trend, elements.chartLegend, report, elements.chartMetric.value, activeIndex);
});
elements.roadSearch.addEventListener("input", () => {
  if (report) renderRoadTable(report.steps[activeIndex].roads);
});
elements.roadFilter.addEventListener("change", () => {
  if (report) renderRoadTable(report.steps[activeIndex].roads);
});
elements.exportRoads.addEventListener("click", exportRoads);
elements.playToggle.addEventListener("click", togglePlayback);
elements.themeToggle.addEventListener("click", () => {
  document.body.classList.toggle("light-theme");
  const light = document.body.classList.contains("light-theme");
  elements.themeToggle.setAttribute("aria-label", light ? "Switch to dark theme" : "Switch to light theme");
  elements.themeToggle.textContent = light ? "☼" : "◐";
});

elements.emptyState.addEventListener("dragover", event => {
  event.preventDefault();
  elements.emptyState.classList.add("dragging");
});
elements.emptyState.addEventListener("dragleave", event => {
  if (!elements.emptyState.contains(event.relatedTarget)) elements.emptyState.classList.remove("dragging");
});
elements.emptyState.addEventListener("drop", event => {
  event.preventDefault();
  elements.emptyState.classList.remove("dragging");
  importFile(event.dataTransfer.files[0]);
});
document.addEventListener("visibilitychange", () => {
  if (document.hidden) stopPlayback();
});
document.addEventListener("keydown", event => {
  if (event.code !== "Space" || !report) return;
  const tag = event.target?.tagName?.toLowerCase();
  if (["input", "select", "textarea", "button"].includes(tag)) return;
  event.preventDefault();
  togglePlayback();
});
