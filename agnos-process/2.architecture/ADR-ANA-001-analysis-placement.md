# ADR-ANA-001: Analysis placement

## Status
Accepted

## Context
RQ-ANA-001, RQ-ANA-002, RQ-ANA-003 are needed both by the console (RQ-CON-002, RQ-CON-004) and by the web page (RQ-WEB-001).

Reconstructed on 2027-01-02 from the source code.

## Decision

### DEC-ANA-001: Analysis module without display
- **Statement**: The `PatchAnalysis` module SHALL expose functions that return data only for their use by the console and by the web page.
- **Rationale**: The header says that these functions do not display anything; `PatchPrinter.cpp` and `HtmlExport.cpp` both call `findParts` and `findRelations`.

## Consequences
- Both displays give the same parts and relations.
- The web page does its own lookup of the single patch usage in `model.js`, with the same rule: a change of RQ-ANA-003 has to be made in both.

## Alternatives Considered
The project kept no record of the alternatives. Those below are the ones that the code rules out; the reasons are inferred from it.
- Analysis inside the printer: the web page would have to do it again.

## Diagram

Entities.

```mermaid
classDiagram
  MultiPatch ..> Part : findParts
  Part *-- VoiceSource
  Part "2" <-- Relation : firstPart, secondPart
  class Part {
    int channel
    int lowNote
    int highNote
    voices
  }
  class Relation {
    bool isLayer
    int lowNote
    int highNote
  }
```

Calls.

```mermaid
sequenceDiagram
  participant P as PatchPrinter
  participant W as HtmlExport
  participant A as PatchAnalysis
  P->>A: findParts(multi)
  A-->>P: parts
  P->>A: findRelations(parts)
  A-->>P: relations
  W->>A: findParts, findRelations
  A-->>W: the same data
```
