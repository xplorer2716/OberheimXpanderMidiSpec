# FTR-BLD-001: Viewer build

## Overview
Makes the program, its page and its tests from the folder `src/XpanderPatchViewer`.

Reconstructed on 2027-01-02 from the source code, parsed with tree-sitter: each requirement states what the code does. Priorities are inferred, no earlier document gives them.

## Stakeholders
- **Owner**: xplorer2716, maintainer
- **Consumers**: Developers, the continuous integration

---

## Functional Requirements

### RQ-BLD-001: Report library verification
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the build is configured, it SHALL use each library of the page only if its SHA-256 is the expected one, and download it only if it is not already there.
- **Rationale**: A page must never include an altered library.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a downloaded file with another hash
  - **When** the build is configured
  - **Then** the file is removed and a warning is given
- **Dependencies**: None
- **Implementation**: `get_report_library` in report/report.cmake

### RQ-BLD-002: Program build without network
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF a library of the page cannot be downloaded, THEN the build SHALL make the program and the tests without `report.html`.
- **Rationale**: Only --html needs the page.
- **Priority**: Should
- **Acceptance Criteria**:
  - **Given** a computer without network
  - **When** the program is built
  - **Then** the executable is made and a warning says that --html will not work
- **Dependencies**: RQ-BLD-001
- **Implementation**: `REPORT_IS_READY` in report/report.cmake

### RQ-BLD-003: Test program registration
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The build SHALL make a test program without dependency and give it to CTest.
- **Rationale**: The tests run with one command on any system.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a finished build
  - **When** ctest is run
  - **Then** XpanderSysExTests is run
- **Dependencies**: None
- **Implementation**: CMakeLists.txt; `check`, `checkEqual`, `main` in tests/XpanderSysExTests.cpp

---

## Non-Functional Requirements

### RQ-BLD-004: Compiler warning count
- **Category**: Non-Functional
- **NFR Type**: Maintainability
- **EARS Type**: Ubiquitous
- **Statement**: The CMake build SHALL stop at any warning of the compiler at its high level (/W4 /WX with MSVC, -Wall -Wextra -Wpedantic -Wshadow -Werror elsewhere).
- **Metric**: 0 warning
- **Measurement Method**: `cmake --build build --config Release` returns 0
- **Priority**: Should
- **Acceptance Criteria**:
  - **Given** a source with an unused variable
  - **When** it is built
  - **Then** the build fails
- **Dependencies**: None
- **Implementation**: CMakeLists.txt

### RQ-BLD-005: Source portability
- **Category**: Non-Functional
- **NFR Type**: Portability
- **EARS Type**: Ubiquitous
- **Statement**: The C++ source SHALL use only standard C++17, and keep the calls to Windows or POSIX between `#ifdef _WIN32` and its `#else`.
- **Metric**: 0 call to a system out of these blocks
- **Measurement Method**: Build with CMAKE_CXX_EXTENSIONS OFF. The continuous integration builds on Windows only
- **Priority**: Should
- **Acceptance Criteria**:
  - **Given** a compiler without extension
  - **When** the program is built
  - **Then** the build succeeds
- **Dependencies**: RQ-BLD-004
- **Implementation**: CMakeLists.txt; `canUseColours`, `programFolder`, `makeHtmlPage` in XpanderPatchViewer.cpp
