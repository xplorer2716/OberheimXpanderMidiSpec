# ADR-WEB-002: Page rendering

## Status
Accepted

## Context
RQ-WEB-005, RQ-WEB-006, RQ-WEB-007, RQ-WEB-008, RQ-WEB-009, RQ-WEB-010 need several views, diagrams, charts and a drawing in three dimensions, in the template of ADR-WEB-001 and with the design system of ADR-DSY-001.

Reconstructed on 2027-01-02 from the source code.

## Decision

### DEC-WEB-004: Plain script without framework
- **Statement**: The page SHALL use plain JavaScript with the element functions `h` and `s` for the creation of every element.
- **Rationale**: These functions always set a text as text, never as HTML, because the names come from the file (RQ-WEB-002).

### DEC-WEB-005: Address fragment for navigation
- **Statement**: The page SHALL use the fragment of the address, such as `#/single/47`, for the choice of the view.
- **Rationale**: The address says what is shown, so the history of the browser works on a local file.

### DEC-WEB-006: Specialised libraries for graphics
- **Statement**: The page SHALL use Apache ECharts for the charts, elkjs for the layout of the diagrams and three.js for the map.
- **Rationale**: These are the three libraries of `report.cmake`; the small drawings are made directly in SVG.

## Consequences
- The scripts share one scope and their order in `bundle.cmake` matters: model, graphs, charts, map3d, app.
- The views are built again at each change of address.
- Without WebGL, the map shows a message.

## Alternatives Considered
The project kept no record of the alternatives. Those below are the ones that the code rules out; the reasons are inferred from it.
- A framework with its own build: one more tool chain.
- Graphics made by hand for everything: the placing of the boxes of a diagram is a hard problem.

## Diagram

Scripts.

```mermaid
classDiagram
  app ..> model
  app ..> graphs
  app ..> charts
  app ..> map3d
  graphs ..> model
  charts ..> model
  map3d ..> model
  charts ..> ECharts
  graphs ..> elkjs
  map3d ..> threejs
```

From the address to the view.

```mermaid
sequenceDiagram
  participant U as User
  participant A as show
  participant V as view function
  U->>A: change of address
  A->>A: stopView, clearCharts
  A->>V: patch
  V-->>A: elements
  A->>A: replaceChildren, showList
```
