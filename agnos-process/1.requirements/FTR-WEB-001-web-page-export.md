# FTR-WEB-001: Web page export

## Overview
Writes the decoded patches in a web page with diagrams, charts and a map of the sounds (option --html).

Reconstructed on 2027-01-02 from the source code, parsed with tree-sitter: each requirement states what the code does. Priorities are inferred, no earlier document gives them.

## Stakeholders
- **Owner**: xplorer2716, maintainer
- **Consumers**: Users with a web browser

---

## Functional Requirements

### RQ-WEB-001: Patch data serialisation
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a page is made, the exporter SHALL write the patches, the counts of the file, the names of the lists, the parts and the relations as JSON.
- **Rationale**: The page must not know the format of the dumps.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a modulation ENV1 to VCF_FRQ of -52, quantized
  - **When** the JSON is made
  - **Then** it holds the source, the destination, the amount -52 and the quantized state
- **Dependencies**: RQ-SYX-004, RQ-ANA-001, RQ-ANA-002
- **Implementation**: `toJson`, `writeSingle`, `writeMulti`, `writeSource`, `JsonWriter` in HtmlExport.cpp

### RQ-WEB-002: Name escaping
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF a text of the file holds a control character, a quote, a backslash, a character above 7EH or "<", THEN the exporter SHALL write it as a \u sequence.
- **Rationale**: A name must not get out of the JSON, nor end the script of the page.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a name that starts with "</"
  - **When** the JSON is made
  - **Then** it holds no "<"
- **Dependencies**: RQ-WEB-001
- **Implementation**: `JsonWriter::text` in HtmlExport.cpp; `fill` in report/model.js sets every text as text, never as HTML

### RQ-WEB-003: Page creation beside file
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN --html is given, the program SHALL write the page in the folder of the file, with its name and the extension .html, and replace a page that is already there.
- **Rationale**: A page can always be made again from the file.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** the file backup.syx
  - **When** the program is called with --html
  - **Then** backup.html is written in the same folder
- **Dependencies**: RQ-WEB-001
- **Implementation**: `makeHtmlPage`, `withoutExtension`, `withoutFolder`, `programFolder` in XpanderPatchViewer.cpp; `writeHtml` in HtmlExport.cpp

### RQ-WEB-004: Page opening in browser
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the page is written on Windows and the output is a console, the program SHALL open it in the browser.
- **Rationale**: A script must not open windows.
- **Priority**: Could
- **Acceptance Criteria**:
  - **Given** an output sent to a file
  - **When** the page is written
  - **Then** no browser is opened
- **Dependencies**: RQ-WEB-003
- **Implementation**: `makeHtmlPage` in XpanderPatchViewer.cpp

### RQ-WEB-005: Memory overview
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the page opens without an address, it SHALL show the warnings, the counts, every patch with its use, the routings of the modulations and the settings of the filters.
- **Rationale**: The whole memory is seen at once.
- **Priority**: Should
- **Acceptance Criteria**:
  - **Given** a page made from a backup
  - **When** it is opened
  - **Then** the overview is shown
- **Dependencies**: RQ-WEB-001, RQ-DSY-001
- **Implementation**: `overview` in report/app.js; `countRoutings`, `routingChart`, `filterModeChart`, `filterScatter` in report/charts.js

### RQ-WEB-006: Single patch view
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a single patch is opened, the page SHALL show the diagram of its signal and modulations, its settings, its modulations and the ten patches with the closest settings, with a modulator that is not used shown pale.
- **Rationale**: What is not used cannot be heard.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a patch without modulation from RAMP 4
  - **When** it is opened
  - **Then** RAMP 4 is pale
- **Dependencies**: RQ-WEB-001, RQ-WEB-008, RQ-DSY-001
- **Implementation**: `singleView` in report/app.js; `singleGraph`, `drawGraph` in report/graphs.js; `usedModules` in report/model.js; `envelopeDrawing`, `waveDrawing`, `trackDrawing` in report/charts.js

### RQ-WEB-007: Multi patch view
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a multi patch is opened, the page SHALL show its voices, zones and vibrato, its parts on a keyboard if it has any, a diagram from the notes to the single patches if it has no problem, and a warning if its layout is the assumed one.
- **Rationale**: Layers and splits are easier to see than to read.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a Matrix-12 multi patch
  - **When** it is opened
  - **Then** the warning about the unverified layout is shown
- **Dependencies**: RQ-WEB-001, ADR-SYX-002, RQ-DSY-001
- **Implementation**: `multiView` in report/app.js; `multiGraph` in report/graphs.js; `keyboardDrawing` in report/charts.js

### RQ-WEB-008: Patch similarity map
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the map is opened, the page SHALL place the single patches in space along the three main directions of their differences, and list the groups with the same settings and the twelve closest pairs; with less than four patches, or no difference, it SHALL say so.
- **Rationale**: Patches with close settings are found without listening to all of them.
- **Priority**: Could
- **Acceptance Criteria**:
  - **Given** a file with three single patches
  - **When** the map is opened
  - **Then** a message says that at least four are needed
- **Dependencies**: RQ-WEB-001, RQ-DSY-001
- **Implementation**: `featuresOf`, `SIMILARITY`, `neighboursOf`, `principalAxes` in report/model.js; `drawMap` in report/map3d.js; `mapView` in report/app.js

### RQ-WEB-009: Envelope atlas
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the atlas is opened, the page SHALL draw two envelopes, chosen by the user, for every single patch on one sheet.
- **Rationale**: Shapes are compared at a glance.
- **Priority**: Could
- **Acceptance Criteria**:
  - **Given** the envelopes 1 and 2 chosen
  - **When** the atlas is opened
  - **Then** both are drawn for each single patch
- **Dependencies**: RQ-WEB-001, RQ-DSY-001
- **Implementation**: `atlasView` in report/app.js; `atlasDrawing` in report/charts.js

### RQ-WEB-010: Patch search by name
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a text is typed in the search field, the page SHALL list the patches of the chosen kind whose name holds it or whose number starts with it.
- **Rationale**: A name is known more often than a number.
- **Priority**: Should
- **Acceptance Criteria**:
  - **Given** a patch named STRINGS
  - **When** "str" is typed
  - **Then** the patch is in the list
- **Dependencies**: RQ-WEB-001, RQ-DSY-001
- **Implementation**: `showList` in report/app.js

---

## Non-Functional Requirements

### RQ-WEB-011: Page availability offline
- **Category**: Non-Functional
- **NFR Type**: Portability
- **EARS Type**: Ubiquitous
- **Statement**: The page SHALL work from its single file, without any request to a network.
- **Metric**: 0 external script, style or font in the page
- **Measurement Method**: Search of `src=` and `<link` in the made page; opening it without network
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a computer without network
  - **When** the page is opened
  - **Then** every view works
- **Dependencies**: RQ-WEB-003, RQ-BLD-001
- **Implementation**: report/bundle.cmake puts the style, the scripts and the libraries in report/page.html
