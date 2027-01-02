# ADR-BLD-001: Build toolchain

## Status
Accepted

## Context
RQ-BLD-001, RQ-BLD-002, RQ-BLD-003, RQ-BLD-004, RQ-BLD-005 need one description for several compilers, and a page made from several files (ADR-WEB-001).

Reconstructed on 2027-01-02 from the source code.

## Decision

### DEC-BLD-001: CMake as reference build
- **Statement**: The project SHALL use CMake for the build of the program, the page and the tests.
- **Rationale**: Only CMake makes `report.html` and the tests; the Visual Studio solution builds the program alone.

### DEC-BLD-002: Pinned downloads with hash
- **Statement**: The build SHALL use fixed versions of the libraries, checked by their SHA-256, for the content of the page.
- **Rationale**: `report.cmake` names each version and hash; the libraries are not in the repository.

## Consequences
- A new version of a library changes `report.cmake`, `page.html` and the folder `licenses`.
- The list of source files is kept twice: `CMakeLists.txt` and `XpanderPatchViewer.vcxproj`.

## Alternatives Considered
The project kept no record of the alternatives. Those below are the ones that the code rules out; the reasons are inferred from it.
- Libraries kept in the repository: large files in the history.
- A package manager for JavaScript: one more tool to install.

## Diagram

Targets.

```mermaid
classDiagram
  XpanderPatchViewer ..> XpanderPatches : links
  XpanderSysExTests ..> XpanderPatches : links
  Report ..> XpanderPatchViewer : after
  Report ..> Libraries : echarts, elk, three
```

Configuration.

```mermaid
sequenceDiagram
  participant D as Developer
  participant C as CMake
  participant N as Network
  D->>C: configure
  loop each library
    C->>C: SHA-256 of the local file
    opt absent or different
      C->>N: download
      C->>C: SHA-256
    end
  end
  alt all right
    C->>C: target Report
  else
    C-->>D: warning, no page
  end
```
