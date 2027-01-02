# PLAN-TRC-001: AGNOS process adoption

## Overview
Sets up AGNOS in the project, describes the existing code with its artifacts, and links the C++ code to them.

## References
- **Requirements**: RQ-TRC-001
- **ADRs**: None

This plan implements the task in the format specified below.

---

## Tasks

### TASK-TRC-001: Reconstruct process artifacts
- **Tier**: M
- **Status**: Done
- **Description**: Install AGNOS with agnos-init, write the features, requirements, decisions and the plan of --clean from the code parsed with tree-sitter, and cite the requirements above each C++ function.
- **Requirement refs**: RQ-TRC-001
- **ADR refs**: None
- **Acceptance Criteria**:
  - **Given** the C++ files and the artifacts
  - **When** every identifier is searched for
  - **Then** each one cited is defined, each C++ function cites at least one, and no code token has changed
- **Dependencies**: TASK-CLN-003
- **Assignee**: AI
- **Verification**: 134 functions and types annotated, same code tokens before and after in the 6 files; no undefined identifier; 20 Mermaid diagrams valid; build without warning. Unit tests: 0 run (`tests: false`).
- **Assumptions**: One task for the three items, as the user asked for "the task". The folder report/ is not annotated. Priorities and discarded alternatives are inferred. The task was written after the work, which the user had asked for.
