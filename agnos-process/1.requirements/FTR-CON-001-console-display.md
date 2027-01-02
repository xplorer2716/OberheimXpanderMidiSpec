# FTR-CON-001: Console patch display

## Overview
Shows the decoded patches as text, in a console or in a text file.

Reconstructed on 2027-01-02 from the source code, parsed with tree-sitter: each requirement states what the code does. Priorities are inferred, no earlier document gives them.

## Stakeholders
- **Owner**: xplorer2716, maintainer
- **Consumers**: Users of the command line, FTR-CLI-001

---

## Functional Requirements

### RQ-CON-001: Single patch display
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a single patch is displayed in full, the printer SHALL show its number, name, every setting by its name on the synthesizer, and the modulations that are used, three on a line.
- **Rationale**: The names are those of the panel.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a decoded single patch
  - **When** it is displayed
  - **Then** its oscillators, filter, FM, lag, LFOs, envelopes, tracking generators, ramps and modulations are shown
- **Dependencies**: RQ-SYX-004
- **Implementation**: `printSingle`, `printModulations`, `followNames`, `vcoWaveNames`, `lagModeNames`, `envelopeModeNames`, `rampModeNames`, `checkedSigned` in PatchPrinter.cpp

### RQ-CON-002: Multi patch display
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a multi patch is displayed in full, the printer SHALL show its voices with the names of their single patches, its zones, its vibrato and, if it has no problem, its parts, layers and splits in words.
- **Rationale**: The values of a patch that was never programmed are not worth a comment.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a decoded multi patch without problem
  - **When** it is displayed
  - **Then** the section IN SHORT gives who plays what
- **Dependencies**: RQ-SYX-005, RQ-SYX-006, RQ-ANA-001, RQ-ANA-002
- **Implementation**: `printMulti`, `printVoices`, `printZones`, `printVibrato`, `printInShort`, `singleOfVoice`, `voicesOfZone`, `vibratoModulation`, `noteName`, `noteRange`, `synthName`, `sourceName`, `zoneInputName`, `panName`, `voiceNumbers` in PatchPrinter.cpp

### RQ-CON-003: Patch list display
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the list is asked for, the printer SHALL show by number the name of each single patch, seven on a line, one line for each multi patch without problem, and the numbers of the other multi patches.
- **Rationale**: A memory holds up to 200 patches.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a file whose patches are in any order
  - **When** its list is displayed
  - **Then** the patches are in the order of their numbers
- **Dependencies**: RQ-SYX-007
- **Implementation**: `printList`, `printSingleList`, `printMultiList`, `printMultiLine`, `programName`, `programNames` in PatchPrinter.cpp

### RQ-CON-004: File synthesis display
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the synthesis is asked for, the printer SHALL show what the file holds, which synthesizer it comes from when the multi patches tell it, which single patches are used, missing or unused, and what was skipped or damaged.
- **Rationale**: The user sees at once whether a backup is complete.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a file with single patches only
  - **When** its synthesis is displayed
  - **Then** it says that a single patch dump does not tell which synthesizer
- **Dependencies**: RQ-SYX-008, RQ-SYX-009, RQ-SYX-010, RQ-ANA-003
- **Implementation**: `printSynthesis`, `printSynth`, `printMultiCounts`, `printSingleCounts`, `printSingleUses`, `printOtherMessages` in PatchPrinter.cpp

### RQ-CON-005: Undecoded dump display
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a dump of another size is displayed, the printer SHALL show its values, ten on a line, and the same values as text.
- **Rationale**: A reader could find the name, and thus the layout.
- **Priority**: Could
- **Acceptance Criteria**:
  - **Given** a multi patch dump of a wrong size
  - **When** every patch is displayed
  - **Then** the title NOT DECODED and the values are shown
- **Dependencies**: RQ-SYX-008
- **Implementation**: `printUndecoded` in PatchPrinter.cpp

### RQ-CON-006: Control character neutralisation
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF a name holds a character out of space to tilde, THEN the printer SHALL show a dot in its place.
- **Rationale**: Some characters are commands for a console.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a name that holds the character ESC
  - **When** it is displayed
  - **Then** no ESC of the name reaches the output
- **Dependencies**: RQ-SYX-003
- **Implementation**: `readable` in PatchPrinter.cpp

### RQ-CON-007: Meaningless value marking
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF a displayed code is out of its list, or a checked number out of its limits, THEN the printer SHALL show it after a question mark, and list the problems of the patch in a warning.
- **Rationale**: The value is shown as received, without passing for a setting.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a filter mode 31
  - **When** the patch is displayed
  - **Then** the text is "?31" and a warning names the filter mode
- **Dependencies**: RQ-SYX-007
- **Implementation**: `checkedNumber`, `checkedSigned`, `problemList`, `printWarning` in PatchPrinter.cpp; `nameOf` in XpanderSysEx.cpp

### RQ-CON-008: Colour emission
- **Category**: Functional
- **EARS Type**: State-driven
- **Statement**: WHILE the colours are on, the printer SHALL put the titles and labels in cyan and the labels of the warnings in yellow with escape sequences.
- **Rationale**: Labels and warnings are found faster.
- **Priority**: Could
- **Acceptance Criteria**:
  - **Given** a file displayed with and without colours
  - **When** the escape sequences are removed from the first text
  - **Then** both texts are the same
- **Dependencies**: RQ-CLI-004
- **Implementation**: `printColoured`, `printTitle`, `printField`, `printWarning` in PatchPrinter.cpp

---

## Non-Functional Requirements

### RQ-CON-009: Display line width
- **Category**: Non-Functional
- **NFR Type**: Usability
- **EARS Type**: Ubiquitous
- **Statement**: The printer SHALL write lines of 100 columns at most, colours excluded.
- **Metric**: 100 columns at most on every line
- **Measurement Method**: `display` in tests/XpanderSysExTests.cpp checks each line of each displayed file
- **Priority**: Should
- **Acceptance Criteria**:
  - **Given** any file
  - **When** it is displayed
  - **Then** no line has more than 100 characters
- **Dependencies**: RQ-CON-001, RQ-CON-002
- **Implementation**: `printWrapped`, `printTitle`, `addWord`, `DISPLAY_WIDTH` in PatchPrinter
