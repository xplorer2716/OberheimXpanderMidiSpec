# ADR-CON-001: Console output mechanism

## Status
Accepted

## Context
RQ-CON-001, RQ-CON-002, RQ-CON-003, RQ-CON-004, RQ-CON-005, RQ-CON-006, RQ-CON-007, RQ-CON-008, RQ-CON-009 need aligned tables, written to a console, to a text file or to the file that the tests read.

Reconstructed on 2027-01-02 from the source code.

## Decision

### DEC-CON-001: Output structure with stream handle
- **Statement**: The printer SHALL use an `Output` structure that holds a C stream and the colour choice for every write.
- **Rationale**: `Output` is the first parameter of each `print` function; the tests give a temporary file in place of the console.

### DEC-CON-002: Escape sequences for colours
- **Statement**: The `printColoured` function SHALL apply ANSI escape sequences for the colours, only when the `Output` structure allows them.
- **Rationale**: One function holds them all, so that a text without colours has the same content.

## Consequences
- The tests read exactly what a user sees.
- The tables use `fprintf` widths: a column holds only text already made safe by `readable`.

## Alternatives Considered
The project kept no record of the alternatives. Those below are the ones that the code rules out; the reasons are inferred from it.
- `std::ostream` with manipulators: longer for tables of fixed columns.
- The colour functions of the Windows console: not portable.

## Diagram

Entities.

```mermaid
classDiagram
  class Output {
    FILE* file
    bool useColours
  }
  PatchPrinter ..> Output
  PatchPrinter ..> SysExFile
  PatchPrinter ..> PatchAnalysis
```

Display of a multi patch.

```mermaid
sequenceDiagram
  participant V as main
  participant P as printMulti
  participant A as PatchAnalysis
  participant O as Output
  V->>P: multi, file
  P->>O: title, warnings, tables
  alt no problem
    P->>A: findParts, findRelations
    A-->>P: parts, relations
    P->>O: IN SHORT
  end
```
