# ADR-WEB-001: Page generation

## Status
Accepted

## Context
RQ-WEB-001, RQ-WEB-002, RQ-WEB-003 and RQ-WEB-011 need a page that works alone, made by a C++ program without dependency.

Reconstructed on 2027-01-02 from the source code.

## Decision

### DEC-WEB-001: Prebuilt template with data mark
- **Statement**: The `writeHtml` function SHALL use a template made by the build, whose mark `@PATCH_DATA@` is replaced, for the creation of each page.
- **Rationale**: The header says that nothing in this file draws: the look is in the folder `report`.

### DEC-WEB-002: Inlined single file page
- **Statement**: The build SHALL apply `bundle.cmake` to put the style, libraries and scripts inside `report.html` for a use without network.
- **Rationale**: The comment of `report.cmake`: a page works alone and without network.

### DEC-WEB-003: Direct buffer for JSON output
- **Statement**: The `JsonWriter` class SHALL use one buffer reserved in advance for the writing of the whole JSON.
- **Rationale**: The header of `HtmlExport.cpp`: this file is written for speed, not as an example. No measure is recorded.

## Consequences
- The program needs `report.html` in its own folder; without it, --html gives an error.
- The C++ code does not change when the look of the page does.
- Each page holds the libraries.

## Alternatives Considered
The project kept no record of the alternatives. Those below are the ones that the code rules out; the reasons are inferred from it.
- Libraries loaded from a server: no use without network.
- HTML written by the C++ code: the look would be spread in the program.
- A JSON library: a dependency.

## Diagram

Entities.

```mermaid
classDiagram
  class JsonWriter {
    open()
    close()
    number()
    text()
    code()
    bits()
    finish()
  }
  toJson ..> JsonWriter
  toJson ..> SysExFile
  writeHtml ..> ReportTemplate
  ReportTemplate <.. bundle : build
  writeHtml ..> Page : creates
```

Creation of a page.

```mermaid
sequenceDiagram
  participant B as CMake build
  participant M as makeHtmlPage
  participant J as toJson
  participant W as writeHtml
  B->>B: bundle.cmake makes report.html
  M->>J: SysExFile, title
  J-->>M: JSON
  M->>W: template, page name, JSON
  W->>W: before the mark, JSON, after the mark
  W-->>M: error or empty text
```
