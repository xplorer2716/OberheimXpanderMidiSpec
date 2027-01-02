# ADR-CLI-001: Argument interpretation

## Status
Accepted

## Context
RQ-CLI-001, RQ-CLI-002, RQ-CLI-003, RQ-CLI-004, RQ-CLI-005, RQ-CLI-006, RQ-CLI-007 need the arguments to be read, and a single answer when several displays are asked for.

Reconstructed on 2027-01-02 from the source code.

## Decision

### DEC-CLI-001: Options structure from hand-written parser
- **Statement**: The program SHALL use one hand-written function that fills an `Options` structure for the reading of the arguments.
- **Rationale**: The README says that the source has no dependency; twelve options do not need a library.

### DEC-CLI-002: Fixed order between displays
- **Statement**: The `main` function SHALL apply the order help, clean, html, chosen patches, all, list, summary for the choice of a single action.
- **Rationale**: The README documents this order: only the first one counts.

## Consequences
- A new option changes the structure, the parser, the help, `main` and the README.
- No combination of options is an error, even when one of them has no effect.

## Alternatives Considered
The project kept no record of the alternatives. Those below are the ones that the code rules out; the reasons are inferred from it.
- A library for the arguments: a dependency for a few options.
- An error when several displays are asked for.

## Diagram

Entities.

```mermaid
classDiagram
  class Options {
    fileName
    showHelp
    showList
    showSummary
    showAll
    makeHtml
    makeClean
    singles
    multis
    withSinglesOfMultis
    useColours
  }
  main ..> Options
  main ..> SysExFile
```

Order of the actions.

```mermaid
flowchart TD
  A[readOptions] -->|error| Z[help, returns 1]
  A --> B{help?} -->|yes| H[help]
  B -->|no| L[loadFile, decodeFile]
  L --> C{clean?} -->|yes| C1[makeCleanFile]
  C -->|no| W{html?} -->|yes| W1[makeHtmlPage]
  W -->|no| N{numbers?} -->|yes| N1[showChosenPatches]
  N -->|no| D[all or list, then synthesis]
```
