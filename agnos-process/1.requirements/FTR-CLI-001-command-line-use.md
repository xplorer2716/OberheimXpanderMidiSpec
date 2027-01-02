# FTR-CLI-001: Command line use

## Overview
The program `XpanderPatchViewer`: reads the options and the file, then calls the display, the web page or the cleaning.

Reconstructed on 2027-01-02 from the source code, parsed with tree-sitter: each requirement states what the code does. Priorities are inferred, no earlier document gives them.

## Stakeholders
- **Owner**: xplorer2716, maintainer
- **Consumers**: Users, scripts, the continuous integration

---

## Functional Requirements

### RQ-CLI-001: Option parsing
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the program starts, it SHALL accept one file and its options in any order, and refuse an unknown option, a second file, a missing file name, or a patch number that is not made of 1 to 3 digits, with a message and the help.
- **Rationale**: A wrong command must not give a partial result.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** the arguments "a.syx --single x"
  - **When** the program starts
  - **Then** it shows that --single needs a patch number, then the help
- **Dependencies**: None
- **Implementation**: `readOptions`, `parseNumber`, `Options` in XpanderPatchViewer.cpp

### RQ-CLI-002: Default display selection
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN no display is chosen, the program SHALL show every patch in full if the file holds 7 patches at most, else the list, then the synthesis in both cases.
- **Rationale**: A multi patch and its six single patches make 7.
- **Priority**: Should
- **Acceptance Criteria**:
  - **Given** a file of 200 patches
  - **When** it is opened without option
  - **Then** the list and the synthesis are shown
- **Dependencies**: RQ-CON-001, RQ-CON-002, RQ-CON-003, RQ-CON-004
- **Implementation**: `main`, `showAllPatches` in XpanderPatchViewer.cpp

### RQ-CLI-003: Patch selection by number
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN patch numbers are given with --single or --multi, the program SHALL show these patches in full, and the single patches used by these multi patches once each unless --no-singles is given.
- **Rationale**: A multi patch is understood with its sounds.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a multi patch with two voices on the single patch 22
  - **When** the program is called with --multi
  - **Then** the single patch 22 is shown once
- **Dependencies**: RQ-SYX-010, RQ-CON-001, RQ-CON-002
- **Implementation**: `showChosenPatches` in XpanderPatchViewer.cpp

### RQ-CLI-004: Colour availability detection
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The program SHALL use colours only when the output is a console that accepts them, the variable NO_COLOR is not set and --no-color is not given.
- **Rationale**: A text file must not hold escape sequences.
- **Priority**: Should
- **Acceptance Criteria**:
  - **Given** an output sent to a file
  - **When** the program runs
  - **Then** the text holds no escape sequence
- **Dependencies**: None
- **Implementation**: `canUseColours` in XpanderPatchViewer.cpp

### RQ-CLI-005: Unreadable file report
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF the file cannot be opened, THEN the program SHALL name it on the error stream and return 1.
- **Rationale**: The user sees which name is wrong.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** the name of a file that does not exist
  - **When** the program runs
  - **Then** the error names this file
- **Dependencies**: None
- **Implementation**: `loadFile`, `main` in XpanderPatchViewer.cpp

### RQ-CLI-006: Exit status reporting
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The program SHALL return 0 when it did what was asked for, and 1 when an option is wrong, the file is unreadable, a chosen patch is absent, no patch could be decoded without --html, or the page or the clean file could not be written.
- **Rationale**: A script can test the result.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a file without the single patch 12
  - **When** the program is called with --single 12
  - **Then** it returns 1
- **Dependencies**: RQ-CLI-001
- **Implementation**: `main` in XpanderPatchViewer.cpp

### RQ-CLI-007: Help display
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN --help is given, the program SHALL show its options and return 0, before any other option.
- **Rationale**: The options are explained without the README.
- **Priority**: Should
- **Acceptance Criteria**:
  - **Given** the arguments "--help --all"
  - **When** the program runs
  - **Then** only the help is shown
- **Dependencies**: RQ-CLI-001
- **Implementation**: `HELP`, `main` in XpanderPatchViewer.cpp

---

## Non-Functional Requirements

None.
