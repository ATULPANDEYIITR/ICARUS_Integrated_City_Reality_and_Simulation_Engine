import { aggregateStep, finiteNumber, formatNumber, formatPercent } from "./report.js";

const SVG_NS = "http://www.w3.org/2000/svg";

function svgElement(name, attributes = {}, text = null) {
  const node = document.createElementNS(SVG_NS, name);
  Object.entries(attributes).forEach(([key, value]) => node.setAttribute(key, String(value)));
  if (text !== null) node.textContent = text;
  return node;
}

const metricConfig = {
  travelTime: { label: "Journey time", unit: "min", color: "#55d8ee", getter: value => value.travelTime, formatter: value => formatNumber(value, 1) + " min" },
  capacity: { label: "Capacity available", unit: "%", color: "#c5f36b", getter: value => value.capacity, formatter: value => formatPercent(value) },
  demand: { label: "Total demand", unit: "trips", color: "#b7a2ff", getter: value => value.demand, formatter: value => formatNumber(value) },
  unservedShare: { label: "Unserved share", unit: "%", color: "#ff758b", getter: value => value.unservedShare, formatter: value => formatPercent(value) },
  congestedRoads: { label: "Congested roads", unit: "roads", color: "#ffb36b", getter: value => value.congestedRoads, formatter: value => formatNumber(value) }
};

export function renderTrendChart(container, legend, report, metricKey, activeIndex) {
  container.replaceChildren();
  legend.replaceChildren();
  const config = metricConfig[metricKey] || metricConfig.travelTime;
  const values = report.steps.map(step => config.getter(aggregateStep(step)));
  const valid = values.filter(finiteNumber);
  if (valid.length === 0) {
    const message = document.createElement("div");
    message.className = "placeholder-message";
    message.textContent = "This metric is not present in the imported report.";
    container.append(message);
    return;
  }

  const width = 720;
  const height = 166;
  const left = 48;
  const right = 14;
  const top = 12;
  const bottom = 24;
  const chartWidth = width - left - right;
  const chartHeight = height - top - bottom;
  let min = Math.min(...valid);
  let max = Math.max(...valid);
  if (min === max) {
    const padding = Math.abs(min) > 0 ? Math.abs(min) * 0.15 : 1;
    min -= padding;
    max += padding;
  } else {
    const padding = (max - min) * 0.12;
    min -= padding;
    max += padding;
  }

  const xAt = index => report.steps.length === 1
    ? left + chartWidth / 2
    : left + (index / (report.steps.length - 1)) * chartWidth;
  const yAt = value => top + ((max - value) / (max - min)) * chartHeight;
  const points = values.map((value, index) => finiteNumber(value) ? [xAt(index), yAt(value)] : null);
  const plotted = points.filter(Boolean);
  const pathData = points.reduce((result, point) => {
    if (!point) return result;
    return result + (result ? " L " : "M ") + point[0].toFixed(2) + " " + point[1].toFixed(2);
  }, "");

  const svg = svgElement("svg", {
    viewBox: "0 0 " + width + " " + height,
    role: "img",
    "aria-label": config.label + " over " + report.steps.length + " simulation steps"
  });
  const defs = svgElement("defs");
  const gradient = svgElement("linearGradient", { id: "chart-fill", x1: "0", y1: "0", x2: "0", y2: "1" });
  gradient.append(
    svgElement("stop", { offset: "0%", "stop-color": config.color, "stop-opacity": ".45" }),
    svgElement("stop", { offset: "100%", "stop-color": config.color, "stop-opacity": "0" })
  );
  defs.append(gradient);
  svg.append(defs);

  for (let index = 0; index <= 3; index += 1) {
    const y = top + (chartHeight / 3) * index;
    svg.append(svgElement("line", { x1: left, y1: y, x2: width - right, y2: y, class: "chart-grid-line" }));
    const tickValue = max - ((max - min) / 3) * index;
    let label = formatNumber(tickValue, metricKey === "travelTime" ? 1 : 0);
    if (metricKey === "capacity" || metricKey === "unservedShare") label = formatPercent(tickValue, 0);
    svg.append(svgElement("text", { x: left - 9, y: y + 3, "text-anchor": "end", class: "chart-axis-label" }, label));
  }

  if (pathData) {
    const area = pathData + " L " + plotted[plotted.length - 1][0] + " " + (top + chartHeight) +
      " L " + plotted[0][0] + " " + (top + chartHeight) + " Z";
    svg.append(svgElement("path", { d: area, class: "chart-area" }));
    svg.append(svgElement("path", { d: pathData, class: "chart-line", stroke: config.color }));
  }

  const activePoint = points[Math.max(0, Math.min(activeIndex, points.length - 1))];
  if (activePoint) {
    svg.append(svgElement("line", {
      x1: activePoint[0], x2: activePoint[0], y1: top, y2: top + chartHeight, class: "chart-active-line"
    }));
    svg.append(svgElement("circle", { cx: activePoint[0], cy: activePoint[1], r: 5.5, class: "chart-active-point" }));
  }

  const tickIndices = [...new Set([0, Math.floor((report.steps.length - 1) / 2), report.steps.length - 1])];
  tickIndices.forEach(index => {
    const label = "STEP " + (report.steps[index].step + 1);
    svg.append(svgElement("text", {
      x: xAt(index), y: height - 5, "text-anchor": "middle", class: "chart-axis-label"
    }, label));
  });

  container.append(svg);
  const legendItem = document.createElement("span");
  const marker = document.createElement("i");
  marker.style.background = config.color;
  legendItem.append(marker, document.createTextNode(config.label + " · " + config.unit));
  legend.append(legendItem);

  const activeValue = values[activeIndex];
  const label = document.createElement("span");
  label.className = "chart-current-value";
  label.textContent = finiteNumber(activeValue) ? "SELECTED " + config.formatter(activeValue) : "SELECTED —";
  legend.append(label);
}

function roadColor(road, bridgeSet) {
  if (road.closed) return "#ff758b";
  if (road.disrupted) return "#ffb36b";
  if (finiteNumber(road.utilization) && road.utilization > 1) return "#ffb36b";
  if (bridgeSet.has(road.id)) return "#b7a2ff";
  return "#55d8ee";
}

function abbreviated(value) {
  return value.length > 12 ? value.slice(0, 10) + "…" : value;
}

export function renderNetworkGraph(container, caption, report, step) {
  container.replaceChildren();
  const roads = step.roads || [];
  const zones = [...new Set(roads.flatMap(road => [road.from_zone, road.to_zone]))].sort();
  if (zones.length === 0) {
    const message = document.createElement("div");
    message.className = "network-empty";
    message.textContent = "No road links are present in this step.";
    container.append(message);
    caption.textContent = "No road endpoints available in the selected step.";
    return;
  }

  const maxNodes = 64;
  const visibleZones = zones.slice(0, maxNodes);
  const visibleSet = new Set(visibleZones);
  const visibleRoads = roads.filter(road => visibleSet.has(road.from_zone) && visibleSet.has(road.to_zone)).slice(0, 180);
  const bridgeSet = new Set(report.network_topology?.bridge_road_ids || []);
  const articulationSet = new Set(report.network_topology?.articulation_zone_ids || []);
  const width = 760;
  const height = 256;
  const cx = width / 2;
  const cy = height / 2;
  const radiusX = Math.min(320, 118 + visibleZones.length * 3.1);
  const radiusY = Math.min(102, 42 + visibleZones.length * 1.05);
  const positions = new Map();

  visibleZones.forEach((zone, index) => {
    const angle = -Math.PI / 2 + ((Math.PI * 2 * index) / visibleZones.length);
    positions.set(zone, {
      x: cx + Math.cos(angle) * radiusX,
      y: cy + Math.sin(angle) * radiusY
    });
  });

  const svg = svgElement("svg", {
    viewBox: "0 0 " + width + " " + height,
    role: "img",
    "aria-label": "Schematic directed road network with " + visibleZones.length + " visible zones"
  });
  const defs = svgElement("defs");
  const marker = svgElement("marker", {
    id: "icarus-arrow", markerWidth: 7, markerHeight: 7, refX: 5, refY: 3.5,
    orient: "auto", markerUnits: "strokeWidth"
  });
  marker.append(svgElement("path", { d: "M0,0 L7,3.5 L0,7 z", fill: "#8da4c4" }));
  defs.append(marker);
  svg.append(defs);

  const pairCounts = new Map();
  visibleRoads.forEach((road, index) => {
    const start = positions.get(road.from_zone);
    const end = positions.get(road.to_zone);
    const key = road.from_zone + "|" + road.to_zone;
    const offsetIndex = pairCounts.get(key) || 0;
    pairCounts.set(key, offsetIndex + 1);
    const dx = end.x - start.x;
    const dy = end.y - start.y;
    const length = Math.max(1, Math.hypot(dx, dy));
    const offset = (offsetIndex % 5) * 7 + (index % 2 ? 3 : -3);
    const controlX = (start.x + end.x) / 2 - (dy / length) * offset;
    const controlY = (start.y + end.y) / 2 + (dx / length) * offset;
    const color = roadColor(road, bridgeSet);
    const path = svgElement("path", {
      d: "M " + start.x.toFixed(1) + " " + start.y.toFixed(1) +
        " Q " + controlX.toFixed(1) + " " + controlY.toFixed(1) +
        " " + end.x.toFixed(1) + " " + end.y.toFixed(1),
      stroke: color,
      class: bridgeSet.has(road.id) ? "network-edge bridge" : "network-edge",
      "marker-end": "url(#icarus-arrow)",
      "data-road-id": road.id
    });
    const title = svgElement("title", {}, road.id + ": " + road.from_zone + " → " + road.to_zone +
      " · " + (road.closed ? "closed" : "utilization " + formatPercent(road.utilization)));
    path.append(title);
    svg.append(path);
  });

  visibleZones.forEach(zone => {
    const point = positions.get(zone);
    const isArticulation = articulationSet.has(zone);
    const circle = svgElement("circle", {
      cx: point.x, cy: point.y, r: isArticulation ? 7 : 5.5,
      fill: isArticulation ? "#b7a2ff" : "#18344e",
      stroke: isArticulation ? "#d4c9ff" : "#55d8ee",
      class: "network-node"
    });
    circle.append(svgElement("title", {}, zone + (isArticulation ? " · articulation zone" : "")));
    svg.append(circle);
    svg.append(svgElement("text", {
      x: point.x, y: point.y - 11, class: "network-node-label"
    }, abbreviated(zone)));
  });

  container.append(svg);
  const totalZones = report.network_topology?.zone_count ?? zones.length;
  const clipped = zones.length > visibleZones.length || visibleRoads.length < roads.length;
  caption.textContent = "DIRECTIONAL SCHEMATIC · " + visibleZones.length + " OF " +
    formatNumber(totalZones) + " ZONES SHOWN · " + visibleRoads.length + " OF " +
    roads.length + " LINKS DRAWN · NOT GEOREFERENCED" + (clipped ? " · VIEW LIMIT APPLIED" : "");
}
