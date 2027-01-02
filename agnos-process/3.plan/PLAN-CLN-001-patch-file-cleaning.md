# PLAN-CLN-001: Patch file cleaning

## Overview
Adds the option --clean to the viewer: a copy of a file with its patch dumps only.

**This plan is a reconstruction.** The option was written on 2027-01-02, before AGNOS was set up in the project. The plan shows the tasks as the process would have cut them; they were not presented for approval before the work, and the tests were not written first. The verifications were run again on 2027-01-02, after the reconstruction.

## References
- **Requirements**: RQ-CLN-001, RQ-CLN-002, RQ-CLN-003, RQ-CLN-004, RQ-CLN-005, RQ-CLN-006, RQ-CLN-007
- **ADRs**: ADR-CLN-001, ADR-SYX-001, ADR-SYX-002, ADR-CLI-001

This plan implements the tasks in the format specified below.

---

## Tasks

### TASK-CLN-001: Collect patch dump bytes
- **Tier**: L
- **Status**: Done
- **Description**: Add the field `patchDumps` to `SysExFile`, and fill it in `decodeMessage` with the bytes of each decoded dump, its F7H included. Add the checks to `testOtherMessages`, `testDamagedFiles` and `testBackup`.
- **Requirement refs**: RQ-CLN-001, RQ-CLN-002, RQ-CLN-003
- **ADR refs**: ADR-CLN-001, ADR-SYX-001
- **Acceptance Criteria**:
  - **Given** a file with a dump that holds a byte F8H, a dump without its F7H, a truncated dump and one of a wrong size
  - **When** it is decoded
  - **Then** `patchDumps` holds the first two dumps, complete, without F8H, and nothing else
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: Build without warning. A file made for this criterion gives 798 bytes, equal to twice the original dump of 399 bytes. A clean file cleaned again gives the same SHA-256. Unit tests: not run in this session (`tests: false`), 0 run; they passed on 2027-01-02 before the session (5441 checks, 0 failed), and the code tokens have not changed since.
- **Assumptions**: Tier L, because a public structure changes. The bytes are collected even when --clean is not given.

### TASK-CLN-002: Write clean patch file
- **Tier**: M
- **Status**: Done
- **Description**: Add the option --clean to `readOptions`, the help and `main`, and the function `makeCleanFile` that writes the copy, warns and shows the result. Move the removal of the extension from `makeHtmlPage` to `withoutExtension`.
- **Requirement refs**: RQ-CLN-001, RQ-CLN-003, RQ-CLN-004, RQ-CLN-005, RQ-CLN-006, RQ-CLN-007, RQ-CLI-001, RQ-CLI-006, RQ-WEB-003
- **ADR refs**: ADR-CLN-001, ADR-CLI-001, ADR-SYX-002
- **Acceptance Criteria**:
  - **Given** OberheimMatrix12FactoryPatches.syx, 65076 bytes and 283 messages
  - **When** the program is called with --clean, then a second time
  - **Then** the first call writes the 200 patch dumps and returns 0, the second one changes nothing and returns 1
- **Dependencies**: TASK-CLN-001
- **Assignee**: AI
- **Verification**: First call: returns 0, "64200 bytes of 65076", "83 other Oberheim messages" removed; the copy holds 100 messages of 399 bytes and 100 of 243 bytes, no other byte. Second call: returns 1, "already exists", same SHA-256. Truncated dump and dump of 267 bytes: one warning each, with number, place and sizes; "Repaired: 1". Text file: returns 1, no file written. `makeCleanFile` has no unit test.
- **Assumptions**: Name `-clean.syx` and refusal to replace a file, chosen without asking. Dumps of a wrong size are left out, because the user asked for what the specification describes.

### TASK-CLN-003: Document cleaning option
- **Tier**: M
- **Status**: Done
- **Description**: Describe --clean in the README: table of the options, order of the displays, example, returned value, and a paragraph on what is kept, removed, repaired and left out.
- **Requirement refs**: RQ-CLN-001, RQ-CLN-002, RQ-CLN-003, RQ-CLN-004, RQ-CLN-005
- **ADR refs**: ADR-CLN-001
- **Acceptance Criteria**:
  - **Given** the README
  - **When** a reader looks for --clean
  - **Then** the README gives the name of the new file, what it holds and what happens when it exists
- **Dependencies**: TASK-CLN-002
- **Assignee**: AI
- **Verification**: `--clean` is on the lines 991, 995, 1003, 1012 of README.md; line 1012 gives the name, the content and the refusal to replace a file.
- **Assumptions**: None
