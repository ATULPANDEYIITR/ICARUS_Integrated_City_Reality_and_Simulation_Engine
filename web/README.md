# ICARUS local report dashboard

A browser-based report explorer for the existing ICARUS C++17 simulation engine. It consumes the engine's version 1 JSON report. It does not run or control simulations.

## Start the dashboard

Generate a report from the repository root:

~~~bash
./build/icarus --scenario-dir data/network_demo --steps 24 --start-hour 6 --output reports/network.json
~~~

Start the Python static server from the repository root:

~~~bash
python -m http.server 8080 --directory web
~~~

Open http://localhost:8080 in a modern browser and select the report JSON file. The dashboard uses JavaScript modules, so serve it over localhost rather than opening index.html directly with a file URL.

## Interactions

- **Import:** select a generated ICARUS JSON report or drop the file onto the initial import panel.
- **Snapshot:** inspect demand, served trips, weighted journey time, and capacity availability for the selected step.
- **Performance:** switch between journey time, capacity availability, total demand, unserved share, and congested road count.
- **Network:** inspect a direction-aware schematic of road endpoints, with bridge and articulation indicators from static topology analysis.
- **Road inventory:** search by road or zone, filter by open/congested/disrupted/closed state, and export the filtered rows to CSV.
- **Time control:** scrub steps or play/pause the simulation timeline. Space toggles playback when focus is not in a form control.
- **Appearance:** switch between dark and light themes.

## Report support and limits

The dashboard accepts engine = ICARUS and schema_version = 1 reports with at least one simulation step. Reports without the optional network_topology object still display available step metrics and road data; topology summary values are shown as unavailable.

The file importer validates the report structure before rendering. The local import size limit is 25 MB and the step limit is 10,000. For readability, the schematic can draw up to 64 zone endpoints and 180 links at once. When a larger network is present, the caption reports the displayed subset.

The network drawing is a schematic generated from endpoint identifiers. It has no latitude/longitude geometry and is not a geographic map. Bridge and articulation fields describe static graph structure, not traffic-weighted or event-aware road criticality.

The dashboard is not a GIS, traffic control system, calibrated forecast, or live digital twin. It does not include signal timing, junction queues, spillback, demand response, live traffic feeds, or geospatial coordinates.

## Privacy and implementation

- The selected file is read using the browser File API and processed in the current page.
- The report is not sent to an application backend.
- The dashboard does not store imported report data in local storage or IndexedDB.
- No third-party JavaScript packages or runtime CDN assets are required.
- Fonts use installed system font stacks; no remote font service is contacted.
- CSV export is generated locally in the browser.

When hosting the dashboard, serve it from a trusted origin over HTTPS. Treat report files as potentially sensitive because they may contain detailed network and demand information.
