# ADR-SYX-001: Decoded data representation

## Status
Accepted

## Context
RQ-SYX-001, RQ-SYX-002, RQ-SYX-003, RQ-SYX-004, RQ-SYX-005, RQ-SYX-006, RQ-SYX-007, RQ-SYX-008, RQ-SYX-009, RQ-SYX-010, RQ-SYX-011 need one representation of the patches, used by the display (FTR-CON-001), the web page (FTR-WEB-001) and the cleaning (FTR-CLN-001). The source is also an example that explains the protocol to its readers.

Reconstructed on 2027-01-02 from the source code.

## Decision

### DEC-SYX-001: Plain structures for decoded patches
- **Statement**: The decoder SHALL expose plain structures without behaviour, gathered in `SysExFile`, for the use of the decoded patches by the other modules.
- **Rationale**: The header says the structures follow the blocks of the dump; `XpanderSysEx` includes no other file of the project.

### DEC-SYX-002: Size check ahead of any decoding
- **Statement**: The `decodeMessage` function SHALL apply the exact size check before any layout for the safety of the reads by index.
- **Rationale**: The comment of `decodeMessage`: the functions above never read past the end of the values.

### DEC-SYX-003: Problem list inside each patch
- **Statement**: The decoder SHALL use a list of problems in each patch for the values that mean nothing, without refusing the patch.
- **Rationale**: The comment of `checkSingle`: real patches have such codes, so this is not an error.

## Consequences
- The display and the analysis never read bytes.
- The values are kept as received: each reader checks a code before using it as an index, with `nameOf`.
- A new dump size needs a new layout function.

## Alternatives Considered
The project kept no record of the alternatives. Those below are the ones that the code rules out; the reasons are inferred from it.
- Classes with accessors: more code for the same data, and harder to compare with the tables of the README.
- Exceptions or refusal on an unknown code: real patches would be lost.

## Diagram

Entities.

```mermaid
classDiagram
  SysExFile "1" *-- "*" SinglePatch
  SysExFile "1" *-- "*" MultiPatch
  SysExFile "1" *-- "*" UndecodedDump
  SinglePatch *-- "2" Vco
  SinglePatch *-- Vcf
  SinglePatch *-- FmLag
  SinglePatch *-- "5" Lfo
  SinglePatch *-- "5" Envelope
  SinglePatch *-- "3" Track
  SinglePatch *-- "4" Ramp
  SinglePatch *-- "20" Modulation
  MultiPatch *-- "6 or 12" MultiVoice
  MultiPatch *-- "3 or 6" MultiZone
  MultiPatch *-- Vibrato
  MultiVoice *-- VoiceSource
```

Decoding of a file.

```mermaid
sequenceDiagram
  participant C as Caller
  participant F as decodeFile
  participant M as decodeMessage
  participant L as layout function
  C->>F: bytes
  F->>F: cut from F0 to F7
  loop each message
    F->>M: message
    alt known patch of the exact size
      M->>L: values
      L-->>M: patch with its problems
    else other size, cut or foreign
      M->>M: keep, describe or count
    end
  end
  F-->>C: SysExFile
```
