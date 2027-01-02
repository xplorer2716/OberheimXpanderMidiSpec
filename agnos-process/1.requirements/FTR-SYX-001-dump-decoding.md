# FTR-SYX-001: System exclusive dump decoding

## Overview
Turns the bytes of a `.syx` file into patches of an Oberheim Xpander or Matrix-12, and tells what could not be used. The formats are specified in the README.

Reconstructed on 2027-01-02 from the source code, parsed with tree-sitter: each requirement states what the code does. Priorities are inferred, no earlier document gives them.

## Stakeholders
- **Owner**: xplorer2716, maintainer
- **Consumers**: FTR-ANA-001, FTR-CON-001, FTR-WEB-001, FTR-CLN-001

---

## Functional Requirements

### RQ-SYX-001: Message extraction
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a file is decoded, the decoder SHALL cut its bytes into messages that go from F0H to F7H, skip the bytes F8H to FFH found inside a message, end a message at any other byte above 7FH, and count the bytes outside of any message.
- **Rationale**: A dump recorded from MIDI may hold clock bytes and channel messages.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a file with a single patch dump that has a byte F8H in its middle
  - **When** it is decoded
  - **Then** the patch is decoded and the byte is counted as outside of any message
- **Dependencies**: None
- **Implementation**: `decodeFile`, `Message` in XpanderSysEx.cpp

### RQ-SYX-002: Patch dump recognition
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a message starts with F0H 10H, has 01H as its fourth byte and holds at least 6 bytes, the decoder SHALL recognise a single patch (device 02H, type 00H), an Xpander multi patch (device 02H, type 01H) or a Matrix-12 multi patch (device 04H, type 01H).
- **Rationale**: The device number is the only difference between the multi patches of the two synthesizers.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a message F0 10 04 01 01 07 of 243 bytes
  - **When** it is decoded
  - **Then** it is a Matrix-12 multi patch with the program number 7
- **Dependencies**: RQ-SYX-001
- **Implementation**: `decodeMessage` in XpanderSysEx.cpp

### RQ-SYX-003: Value reconstruction
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a patch dump is read, the decoder SHALL make each value from two bytes, bits 0 to 6 of the first one and bit 0 of the second one as bit 7, and ignore the other bits of the second byte.
- **Rationale**: A MIDI data byte holds 7 bits, a value of the synthesizer holds 8.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** the bytes 2A 7E
  - **When** they are joined
  - **Then** the value is 42, as for 2A 00
- **Dependencies**: RQ-SYX-002
- **Implementation**: `joinBytes`, `readValues`, `toSigned`, `readName` in XpanderSysEx.cpp

### RQ-SYX-004: Single patch decoding
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a single patch dump holds 196 values, the decoder SHALL give its name, two oscillators, filter, FM, lag, five LFOs, five envelopes, three tracking generators, four ramps and twenty modulations.
- **Rationale**: It is the sound itself, and the format is the same for both synthesizers.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a modulation stored as 26, F4H, 46
  - **When** the patch is decoded
  - **Then** the modulation goes from LEV2 to LAG_SPD, with the amount -52, quantized
- **Dependencies**: RQ-SYX-003
- **Implementation**: `decodeSingle`, `decodeModulation` in XpanderSysEx.cpp

### RQ-SYX-005: Xpander multi patch decoding
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a multi patch dump of an Xpander holds 58 values, the decoder SHALL give its name, six voices, three zones and vibrato.
- **Rationale**: This layout was measured on an instrument.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** the dump xpander-multi-witness-m01.syx, set by hand on an Xpander
  - **When** it is decoded
  - **Then** each setting is the one that was set on the panel
- **Dependencies**: RQ-SYX-003
- **Implementation**: `decodeXpanderMulti`, `decodeSource`, `decodeVibrato` in XpanderSysEx.cpp

### RQ-SYX-006: Twelve-voice multi patch decoding
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a multi patch dump of a Matrix-12 holds 118 values, the decoder SHALL give its name, twelve voices, six zones and vibrato with the assumed layout.
- **Rationale**: The layout fits one file of unknown origin and was never checked on an instrument.
- **Priority**: Should
- **Acceptance Criteria**:
  - **Given** a dump of 243 bytes with the device number 04H
  - **When** it is decoded
  - **Then** the patch has 12 voices and 6 zones, and is marked as a Matrix-12 one
- **Dependencies**: RQ-SYX-003, ADR-SYX-002
- **Implementation**: `decodeMatrix12Multi`, `decodeSource`, `decodeVibrato` in XpanderSysEx.cpp

### RQ-SYX-007: Meaningless value detection
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a patch is decoded, the decoder SHALL list as text each code out of its list of names, each value of a multi patch out of its limits, and a name with a character out of space to underscore.
- **Rationale**: A multi patch that was never programmed holds any number, and some real single patches hold unknown codes.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a single patch whose 196 values are all 255
  - **When** it is decoded
  - **Then** its list of problems is not empty and the patch is kept
- **Dependencies**: RQ-SYX-004, RQ-SYX-005, RQ-SYX-006
- **Implementation**: `checkValue`, `checkCode`, `checkName`, `checkSingle`, `checkMulti`, `sizeOf`, `nameOf` in XpanderSysEx.cpp

### RQ-SYX-008: Damaged dump report
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF a patch dump has another size than the known one, THEN the decoder SHALL not decode it, and SHALL keep its values and sizes when it has its F7H, or describe it as truncated when it has not; a dump whose only missing byte is F7H SHALL be decoded and counted.
- **Rationale**: Guessing the layout of another size would give false settings.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a multi patch dump of 267 bytes where 243 are expected
  - **When** the file is decoded
  - **Then** no multi patch is added, and the description says "267 bytes, 243 expected"
- **Dependencies**: RQ-SYX-002
- **Implementation**: `decodeMessage` in XpanderSysEx.cpp

### RQ-SYX-009: Foreign message counting
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a complete message is not a patch dump, the decoder SHALL count it as an Oberheim message if its second byte is 10H, else as a message of another maker.
- **Rationale**: The user must know what was skipped.
- **Priority**: Should
- **Acceptance Criteria**:
  - **Given** a file with a page select F0 10 02 0B 60 00 F7 and a message F0 43 10 01 F7
  - **When** it is decoded
  - **Then** one Oberheim message and one message of another maker are counted
- **Dependencies**: RQ-SYX-001
- **Implementation**: `decodeMessage` in XpanderSysEx.cpp

### RQ-SYX-010: Latest single patch selection
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a single patch is looked for by its number and the file has several, the decoder SHALL give the last one.
- **Rationale**: It is the one that a synthesizer keeps after it received the file.
- **Priority**: Should
- **Acceptance Criteria**:
  - **Given** a file with two single patches 5
  - **When** the single patch 5 is looked for
  - **Then** the second one is given
- **Dependencies**: RQ-SYX-004
- **Implementation**: `findSingle` in XpanderSysEx.cpp

---

## Non-Functional Requirements

### RQ-SYX-011: Malformed input tolerance
- **Category**: Non-Functional
- **NFR Type**: Reliability
- **EARS Type**: Ubiquitous
- **Statement**: The decoder SHALL accept any content without an abnormal end of the program.
- **Metric**: 0 abnormal end over every cut of a file of three patches, and over 300 damaged copies of it
- **Measurement Method**: `testDamagedFiles` in tests/XpanderSysExTests.cpp
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** a valid file cut at any place, or with 20 bytes replaced by any value
  - **When** it is decoded and displayed
  - **Then** the program goes on to its end
- **Dependencies**: RQ-SYX-001
- **Implementation**: `decodeFile`, `decodeMessage` in XpanderSysEx.cpp
