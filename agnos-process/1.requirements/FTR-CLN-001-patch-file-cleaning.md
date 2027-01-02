# FTR-CLN-001: Patch file cleaning

## Overview
Saves a copy of a file that holds only its single and multi patch dumps, as the MIDI specification describes them (option --clean). Asked for by the maintainer on 2027-01-02, for the file OberheimMatrix12FactoryPatches.syx.

Reconstructed on 2027-01-02 from the source code, parsed with tree-sitter: each requirement states what the code does. Priorities are inferred, no earlier document gives them.

## Stakeholders
- **Owner**: xplorer2716, maintainer
- **Consumers**: Users who keep or exchange banks of patches

---

## Functional Requirements

### RQ-CLN-001: Clean copy creation
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN --clean is given, the program SHALL write next to the file a new one, named with `-clean.syx` in place of the extension, that holds the decoded single and multi patch dumps and nothing else.
- **Rationale**: Page selects and page edits recorded with the dumps are not patches.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a file with 200 patch dumps and 83 other Oberheim messages
  - **When** the program is called with --clean
  - **Then** the new file holds 200 messages, all patch dumps
- **Dependencies**: RQ-SYX-002, RQ-SYX-009, RQ-CLI-001
- **Implementation**: `makeCleanFile` in XpanderPatchViewer.cpp; `decodeMessage`, `SysExFile::patchDumps` in XpanderSysEx

### RQ-CLN-002: Patch dump preservation
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a dump is copied, the program SHALL keep its message bytes and its place among the dumps, without the bytes F8H to FFH that were in its middle.
- **Rationale**: The copy must set the synthesizer as the original does.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a file made of patch dumps only
  - **When** it is cleaned
  - **Then** the new file has the same bytes
- **Dependencies**: RQ-SYX-001
- **Implementation**: `decodeMessage` in XpanderSysEx.cpp

### RQ-CLN-003: Missing end byte repair
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF the only missing byte of a patch dump is its final F7H, THEN the program SHALL add it in the copy and say how many dumps were repaired.
- **Rationale**: Its values are complete.
- **Priority**: Should
- **Acceptance Criteria**:
  - **Given** a single patch dump of 398 bytes without F7H
  - **When** the file is cleaned
  - **Then** the copy holds 399 bytes for it, with F7H at the end
- **Dependencies**: RQ-SYX-008
- **Implementation**: `decodeMessage` in XpanderSysEx.cpp; `makeCleanFile` in XpanderPatchViewer.cpp

### RQ-CLN-004: Omitted dump warning
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF a patch dump is truncated or has another size than the known one, THEN the program SHALL leave it out and describe it on the error stream.
- **Rationale**: The size of the Matrix-12 multi patch is not confirmed: a loss must be seen.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a multi patch dump of a wrong size among valid ones
  - **When** the file is cleaned
  - **Then** a warning gives its number, place and sizes
- **Dependencies**: RQ-SYX-008, ADR-SYX-002
- **Implementation**: `makeCleanFile` in XpanderPatchViewer.cpp

### RQ-CLN-005: Existing file protection
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF the file to write already exists, THEN the program SHALL leave it unchanged, name it on the error stream and return 1.
- **Rationale**: It may be a backup.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a file backup-clean.syx
  - **When** backup.syx is cleaned
  - **Then** backup-clean.syx is not changed and the program returns 1
- **Dependencies**: RQ-CLI-006
- **Implementation**: `makeCleanFile` in XpanderPatchViewer.cpp

### RQ-CLN-006: Empty result refusal
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF the file holds no patch dump that can be kept, THEN the program SHALL write no file and return 1.
- **Rationale**: An empty file is of no use.
- **Priority**: Should
- **Acceptance Criteria**:
  - **Given** a text file
  - **When** it is cleaned
  - **Then** an error says that there is no patch and no file is written
- **Dependencies**: RQ-CLI-006
- **Implementation**: `makeCleanFile` in XpanderPatchViewer.cpp

### RQ-CLN-007: Cleaning result display
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the copy is written, the program SHALL show its name, the patches and bytes kept, and the messages and bytes removed.
- **Rationale**: The user can compare with what was expected.
- **Priority**: Should
- **Acceptance Criteria**:
  - **Given** a file with 83 other Oberheim messages
  - **When** it is cleaned
  - **Then** the text says that 83 were removed
- **Dependencies**: RQ-CLN-001
- **Implementation**: `makeCleanFile` in XpanderPatchViewer.cpp

---

## Non-Functional Requirements

None.
