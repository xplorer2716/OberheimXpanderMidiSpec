# FTR-ANA-001: Multi patch analysis

## Overview
Answers the questions of a musician about a decoded multi patch: which voices play together, on which notes, and which single patches are used.

Reconstructed on 2027-01-02 from the source code, parsed with tree-sitter: each requirement states what the code does. Priorities are inferred, no earlier document gives them.

## Stakeholders
- **Owner**: xplorer2716, maintainer
- **Consumers**: FTR-CON-001, FTR-WEB-001

---

## Functional Requirements

### RQ-ANA-001: Voice grouping by source
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a multi patch is analysed, the analysis SHALL gather the voices that have the same source in one part, ordered by zones, CV inputs, then MIDI channels, with the MIDI channel and the notes that play it.
- **Rationale**: A musician thinks of a group of voices, not of each voice.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a multi patch whose voices 1 and 2 are played by zone 1
  - **When** it is analysed
  - **Then** one part holds voices 1 and 2, with the channel and the limits of zone 1
- **Dependencies**: RQ-SYX-005, RQ-SYX-006
- **Implementation**: `findParts` in PatchAnalysis.cpp

### RQ-ANA-002: Part relation detection
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN two parts can be played by one MIDI channel, the analysis SHALL call them a layer if some notes play both, with these notes, else a split.
- **Rationale**: Layers and splits are the two uses of the zones.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** two zones on channel 1 with the notes 0 to 60 and 50 to 127
  - **When** they are analysed
  - **Then** they are a layer on the notes 50 to 60
- **Dependencies**: RQ-ANA-001
- **Implementation**: `findRelations`, `shareChannel` in PatchAnalysis.cpp

### RQ-ANA-003: Single patch usage lookup
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the use of a single patch is asked for, the analysis SHALL give the numbers of the multi patches that have at least one voice with it, without those that have problems.
- **Rationale**: The numbers of a multi patch that was never programmed cannot be trusted.
- **Priority**: Should
- **Acceptance Criteria**:
  - **Given** a multi patch without problem whose voice 1 uses the single patch 22
  - **When** the use of 22 is asked for
  - **Then** the number of this multi patch is given
- **Dependencies**: RQ-SYX-007
- **Implementation**: `findMultisUsing`, `usesSingle` in PatchAnalysis.cpp

---

## Non-Functional Requirements

None.
