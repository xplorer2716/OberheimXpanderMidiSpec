# ADR-SYX-002: Unconfirmed layout handling

## Status
Accepted

## Context
RQ-SYX-006 decodes the multi patch of the Matrix-12, whose size and layout come from one file of unknown origin. No instrument has confirmed them.

Reconstructed on 2027-01-02 from the source code.

## Decision

### DEC-SYX-004: Assumed layout behind a warning
- **Statement**: The viewer SHALL apply the assumed layout of 118 values to the multi patches with the device number 04H for their display under a visible warning.
- **Rationale**: The values of the 100 multi patches of the only known file fit the ranges; the comment of `decodeMatrix12Multi` says that it was never checked on an instrument.

## Consequences
- The console and the web page show the warning for every Matrix-12 multi patch.
- A dump of another size is shown as raw values (RQ-SYX-008), and is left out of a clean file (RQ-CLN-004).
- A dump from a real Matrix-12 may change this decision.

## Alternatives Considered
The project kept no record of the alternatives. Those below are the ones that the code rules out; the reasons are inferred from it.
- No decoding of these patches: the only known file could not be read.
- Decoding without a warning: an assumption would pass for a fact.

## Diagram

Entities.

```mermaid
classDiagram
  class MultiPatch {
    Synth synth
  }
  class Synth {
    <<enumeration>>
    Xpander
    Matrix12
  }
  MultiPatch --> Synth
  MultiPatch *-- MultiVoice
  MultiPatch *-- MultiZone
```

Choice by the device number, then by the size.

```mermaid
stateDiagram-v2
  [*] --> MultiDump
  MultiDump --> Xpander: device 02
  MultiDump --> Matrix12: device 04
  Matrix12 --> Assumed: 118 values
  Matrix12 --> RawValues: other size
  Assumed --> Warning
  Xpander --> Measured: 58 values
  Xpander --> RawValues: other size
```
