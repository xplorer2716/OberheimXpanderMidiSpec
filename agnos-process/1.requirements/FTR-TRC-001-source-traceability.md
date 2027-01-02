# FTR-TRC-001: Source code traceability

## Overview
Links the process artifacts of AGNOS to the C++ code of the viewer. Asked for by the maintainer on 2027-01-02.

Reconstructed on 2027-01-02 from the source code, parsed with tree-sitter: each requirement states what the code does. Priorities are inferred, no earlier document gives them.

## Stakeholders
- **Owner**: xplorer2716, maintainer
- **Consumers**: Developers, agents

---

## Functional Requirements

### RQ-TRC-001: Requirement citation by functions
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: Each function and each local type of the C++ implementation files, tests included, SHALL cite in the comment just above it the requirement that it fulfils or tests.
- **Rationale**: A search of an identifier gives the code, the tests and the documents.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** the identifier RQ-CLN-005
  - **When** it is searched for in the repository
  - **Then** the requirement, its plan and the function `makeCleanFile` are found
- **Dependencies**: None
- **Implementation**: comments of the .cpp files of src/XpanderPatchViewer. The scripts of report/ are left out, as asked for: FTR-WEB-001 and FTR-DSY-001 name their functions

---

## Non-Functional Requirements

None.
