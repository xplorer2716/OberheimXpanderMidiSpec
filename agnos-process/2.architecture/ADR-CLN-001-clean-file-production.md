# ADR-CLN-001: Clean file production

## Status
Accepted

## Context
RQ-CLN-001, RQ-CLN-002, RQ-CLN-003, RQ-CLN-004, RQ-CLN-005, RQ-CLN-006, RQ-CLN-007 need the bytes of the patch dumps, which the structures of ADR-SYX-001 did not keep, and a destination that puts no file of the user at risk.

Reconstructed on 2027-01-02 from the source code.

## Decision

### DEC-CLN-001: Dump bytes collected during decoding
- **Statement**: The `decodeMessage` function SHALL use the field `patchDumps` of `SysExFile` for the bytes of each dump that it decodes.
- **Rationale**: One rule says what a patch is: a dump is kept if and only if it is displayed.

### DEC-CLN-002: Derived name without replacement
- **Statement**: The program SHALL use the name of the file with `-clean.syx`, refused if it exists, for the destination of the copy.
- **Rationale**: Same place as the page of --html (RQ-WEB-003), but a `.syx` file may be a backup whereas a page can be made again.

## Consequences
- Every decoding keeps one more copy of the dumps, 64200 bytes for a memory of 200 patches.
- The original file is never written.
- A dump of an unknown size is lost in the copy, with a warning: the original must be kept.

## Alternatives Considered
The project kept no record of the alternatives. Those below are the ones that the code rules out; the reasons are inferred from it.
- A second pass over the file, only for the cleaning: two rules that could differ.
- Encoding the decoded patches again: unused bits would be lost, and an encoder would be needed.
- A change of the original file, or a name given by the user: a mistake could destroy a backup.

## Diagram

Entities.

```mermaid
classDiagram
  class SysExFile {
    singles
    multis
    undecoded
    truncated
    patchDumps
  }
  class CleanFile {
    name-clean.syx
  }
  decodeMessage ..> SysExFile : appends dump
  makeCleanFile ..> SysExFile : reads
  makeCleanFile ..> CleanFile : creates
```

Cleaning of a file.

```mermaid
sequenceDiagram
  participant U as User
  participant M as main
  participant D as decodeFile
  participant C as makeCleanFile
  U->>M: backup.syx --clean
  M->>D: bytes
  D-->>M: SysExFile with patchDumps
  M->>C: file, name
  C-->>U: warning for each dump left out
  alt no dump, or file already there
    C-->>U: error, returns 1
  else
    C->>C: write backup-clean.syx
    C-->>U: kept, removed, repaired
  end
```
