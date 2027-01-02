//This file is part of XpanderPatchViewer

//XpanderPatchViewer is free software: you can redistribute it and/or
// modify it under the terms of the GNU General Public License as published by
//the Free Software Foundation, either version 3 of the License, or
//(at your option) any later version.

//XpanderPatchViewer is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.

//You should have received a copy of the GNU General Public License
//along with XpanderPatchViewer.

//============================================================================
// DECODING OF THE PATCH DUMPS
//
// From the top of the file to the bottom, as the data goes:
//   1. bytes to values
//   2. the values of a single patch
//   3. the values of a multi patch: Xpander, then Matrix-12
//   4. cutting a file into messages, and choosing what to do with each one
//
// EXAMPLE: start of the dump of a single patch
//   F0 10 02 01 00 63   0C 00  00 00  1F 00  3F 00  0D 00  02 00 ...
//   F0      start of a system exclusive message
//   10      Oberheim
//   02      device: Xpander or Matrix-12, we cannot know which
//   01      command: a patch follows
//   00      type: single patch (01 would be a multi patch)
//   63      program number, 99
//   0C 00   value 0: frequency of VCO 1, 12 semitones
//   00 00   value 1: detune of VCO 1, 0
//   1F 00   value 2: pulse width, 31
//   3F 00   value 3: volume, 63
//   0D 00   value 4: 13 = 1 + 4 + 8, it follows keyboard, lever 1 and vibrato
//   02 00   value 5: saw wave
//   ... 196 values in all, then F7, end of the message.
//
// Implements FTR-SYX-001, FTR-CLN-001
//============================================================================

#include "XpanderSysEx.h"

// Two functions used everywhere below

// RQ-SYX-007
static int sizeOf(const std::vector<std::string>& names) {
	return static_cast<int>(names.size());
}

// RQ-SYX-007, RQ-CON-007
std::string nameOf(const std::vector<std::string>& names, int code) {
	if (code < 0 || code >= sizeOf(names)) {
		return "?" + std::to_string(code);
	}
	return names[code];
}

//============================================================================
// 1. BYTES TO VALUES
//============================================================================

// Inside a system exclusive message, a byte cannot be higher than 7F (127): bit 7
// is kept for the status bytes, such as F0 and F7. But a value of the synthesizer
// goes up to 255. So each value is sent in two bytes:
//   first byte:  bits 0 to 6 of the value
//   second byte: bit 7 of the value, in its bit 0
// Examples: 2A 00 is 42. 7F 01 is 127 + 128 = 255.
// The other bits of the second byte are sometimes set: they must be ignored.
// RQ-SYX-003
static int joinBytes(unsigned char first, unsigned char second) {
	int value = first & 0x7F;
	if ((second & 0x01) != 0) {
		value = value + 128;
	}
	return value;
}

// The values of a dump, without its first 6 bytes (F0 to the program number)
// RQ-SYX-003
static std::vector<int> readValues(const std::vector<unsigned char>& message) {
	std::vector<int> values;
	for (std::size_t i = 6; i + 1 < message.size(); i = i + 2) {
		values.push_back(joinBytes(message[i], message[i + 1]));
	}
	return values;
}

// Negative numbers (detune, transpose) use the two's complement on 8 bits:
// 255 is -1, 254 is -2, and so on. Example: -1 is 255, sent as 7F 01.
// RQ-SYX-003
static int toSigned(int value) {
	if (value > 127) {
		return value - 256;
	}
	return value;
}

// A name is 8 values, one ASCII code each
// RQ-SYX-003
static std::string readName(const std::vector<int>& values, int start) {
	std::string name;
	for (int i = 0; i < 8; i++) {
		name += static_cast<char>(values[start + i]);
	}
	return name;
}

// Adds a line to the problems if the value is out of its limits
// RQ-SYX-007
static void checkValue(std::vector<std::string>& problems, const std::string& what,
					   int value, int lowest, int highest) {
	if (value < lowest || value > highest) {
		problems.push_back(what + " " + std::to_string(value));
	}
}

// The same for a code: it must be in its list of names
// RQ-SYX-007
static void checkCode(std::vector<std::string>& problems, const std::string& what,
					  int value, const std::vector<std::string>& names) {
	checkValue(problems, what, value, 0, sizeOf(names) - 1);
}

// The synthesizers only use the characters from space to underscore
// RQ-SYX-007
static void checkName(std::vector<std::string>& problems, const std::string& name) {
	for (char character : name) {
		if (character < ' ' || character > '_') {
			problems.push_back("name");
			return;
		}
	}
}

//============================================================================
// 2. SINGLE PATCH
//============================================================================

// A modulation takes 3 values: source, amount, destination. The amount does not
// use the two's complement, its 8 bits are:
//   bits 0 to 5: amount, 0 to 63
//   bit 6 (40):  set if the amount is negative
//   bit 7 (80):  set if the modulation is quantized
// Examples:
//   0C 00  20 00  06 00   source 12 (ENV1), amount +32, destination 6 (VCF_FRQ)
//   1A 00  74 01  2E 00   source 26 (LEV2), 74 01 is F4 = 80 + 40 + 34: quantized,
//                         negative, 52, so -52; destination 46 (LAG_SPD)
// A patch has always 20 modulations. Those that are not used hold codes that are
// not in the lists.
// RQ-SYX-004
static Modulation decodeModulation(int source, int amount, int destination) {
	Modulation modulation;
	modulation.source = source;
	modulation.amount = amount & 0x3F;
	if ((amount & 0x40) != 0) {
		modulation.amount = -modulation.amount;
	}
	modulation.isQuantized = (amount & 0x80) != 0;
	modulation.destination = destination;
	modulation.isUsed = source < sizeOf(MODULATION_SOURCES) && destination < sizeOf(MODULATION_DESTINATIONS);
	return modulation;
}

// Looks for codes that mean nothing. Real patches have some, so this is not an
// error: the patch is shown, with a question mark before these codes.
// RQ-SYX-007, DEC-SYX-003
static void checkSingle(SinglePatch& patch) {
	std::vector<std::string>& problems = patch.problems;
	checkCode(problems, "VCF mode", patch.vcf.mode, FILTER_MODES);
	checkCode(problems, "FM destination", patch.fmLag.fmDestination, FM_DESTINATIONS);
	checkCode(problems, "LAG input", patch.fmLag.lagInput, MODULATION_SOURCES);
	for (int i = 0; i < LFO_COUNT; i++) {
		const std::string name = "LFO" + std::to_string(i + 1);
		checkCode(problems, name + " retrigger mode", patch.lfos[i].retriggerMode, LFO_RETRIGGER_MODES);
		checkCode(problems, name + " wave", patch.lfos[i].wave, LFO_WAVES);
		checkCode(problems, name + " sampled source", patch.lfos[i].sampledSource, MODULATION_SOURCES);
	}
	for (int i = 0; i < ENVELOPE_COUNT; i++) {
		checkCode(problems, "ENV" + std::to_string(i + 1) + " LFO trigger", patch.envelopes[i].triggerLfo, TRIGGER_LFOS);
	}
	for (int i = 0; i < TRACK_COUNT; i++) {
		checkCode(problems, "TRACK" + std::to_string(i + 1) + " input", patch.tracks[i].input, MODULATION_SOURCES);
	}
	for (int i = 0; i < RAMP_COUNT; i++) {
		checkCode(problems, "RAMP" + std::to_string(i + 1) + " LFO trigger", patch.ramps[i].triggerLfo, TRIGGER_LFOS);
	}
	checkName(problems, patch.name);
}

// Reads the 196 values of a single patch. The caller has checked that there are
// 196 of them. "start" is the number of the first value of each block, as in the
// table of the README.
// RQ-SYX-004, DEC-SYX-001
static SinglePatch decodeSingle(int program, const std::vector<int>& values) {
	SinglePatch patch;
	patch.program = program;

	// Values 0 to 11: two oscillators, 6 values each
	for (int i = 0; i < VCO_COUNT; i++) {
		const int start = 0 + 6 * i;
		patch.vcos[i].frequency = values[start];
		patch.vcos[i].detune = toSigned(values[start + 1]);
		patch.vcos[i].pulseWidth = values[start + 2];
		patch.vcos[i].volume = values[start + 3];
		patch.vcos[i].follows = values[start + 4];
		patch.vcos[i].waves = values[start + 5];
	}

	// Values 12 to 17: the filter and the two amplifiers after it
	patch.vcf.frequency = values[12];
	patch.vcf.resonance = values[13];
	patch.vcf.mode = values[14];
	patch.vcf.vca1 = values[15];
	patch.vcf.vca2 = values[16];
	patch.vcf.follows = values[17];

	// Values 18 to 22: frequency modulation, then lag (portamento)
	patch.fmLag.fmAmplitude = values[18];
	patch.fmLag.fmDestination = values[19];
	patch.fmLag.lagInput = values[20];
	patch.fmLag.lagRate = values[21];
	patch.fmLag.lagMode = values[22];

	// Values 23 to 57: five LFOs, 7 values each
	for (int i = 0; i < LFO_COUNT; i++) {
		const int start = 23 + 7 * i;
		patch.lfos[i].speed = values[start];
		patch.lfos[i].retriggerMode = values[start + 1];
		patch.lfos[i].lag = values[start + 2];
		patch.lfos[i].wave = values[start + 3];
		patch.lfos[i].retriggerPoint = values[start + 4];
		patch.lfos[i].sampledSource = values[start + 5];
		patch.lfos[i].amplitude = values[start + 6];
	}

	// Values 58 to 97: five envelopes, 8 values each
	for (int i = 0; i < ENVELOPE_COUNT; i++) {
		const int start = 58 + 8 * i;
		patch.envelopes[i].flags = values[start];
		patch.envelopes[i].triggerLfo = values[start + 1];
		patch.envelopes[i].delay = values[start + 2];
		patch.envelopes[i].attack = values[start + 3];
		patch.envelopes[i].decay = values[start + 4];
		patch.envelopes[i].sustain = values[start + 5];
		patch.envelopes[i].release = values[start + 6];
		patch.envelopes[i].amplitude = values[start + 7];
	}

	// Values 98 to 115: three tracking generators, an input and 5 points each
	for (int i = 0; i < TRACK_COUNT; i++) {
		const int start = 98 + 6 * i;
		patch.tracks[i].input = values[start];
		for (int point = 0; point < TRACK_POINT_COUNT; point++) {
			patch.tracks[i].points[point] = values[start + 1 + point];
		}
	}

	// Values 116 to 127: four ramps, 3 values each
	for (int i = 0; i < RAMP_COUNT; i++) {
		const int start = 116 + 3 * i;
		patch.ramps[i].rate = values[start];
		patch.ramps[i].flags = values[start + 1];
		patch.ramps[i].triggerLfo = values[start + 2];
	}

	// Values 128 to 187: twenty modulations, 3 values each
	for (int i = 0; i < MODULATION_COUNT; i++) {
		const int start = 128 + 3 * i;
		patch.modulations[i] = decodeModulation(values[start], values[start + 1], values[start + 2]);
	}

	// Values 188 to 195: the name
	patch.name = readName(values, 188);

	checkSingle(patch);
	return patch;
}

//============================================================================
// 3. MULTI PATCH
//============================================================================

// What plays a voice is a single number. Its meaning depends on the synthesizer:
//   Xpander:             0-2 zones 1-3, 3-8 CV inputs 1-6, 9-24 MIDI channels 1-16
//   Matrix-12 (ASSUMED): 0-5 zones 1-6, 6-21 MIDI channels 1-16, no CV input
// RQ-SYX-005, RQ-SYX-006
static VoiceSource decodeSource(Synth synth, int value) {
	int firstVoltage = 3;
	int firstChannel = 9;
	if (synth == Synth::Matrix12) {
		firstVoltage = 6;
		firstChannel = 6;
	}
	if (value < firstVoltage) {
		return {SourceKind::Zone, value + 1};
	}
	if (value < firstChannel) {
		return {SourceKind::ControlVoltage, value - firstVoltage + 1};
	}
	if (value < firstChannel + 16) {
		return {SourceKind::MidiChannel, value - firstChannel + 1};
	}
	return {SourceKind::Invalid, value};
}

// The vibrato takes 8 values, in the same order for both synthesizers
// RQ-SYX-005, RQ-SYX-006
static Vibrato decodeVibrato(const std::vector<int>& values, int start) {
	Vibrato vibrato;
	vibrato.speed = values[start];
	vibrato.lag = values[start + 1];
	vibrato.wave = values[start + 2];
	vibrato.amplitude = values[start + 3];
	vibrato.speedSource = values[start + 4];
	vibrato.amplitudeSource = values[start + 5];
	vibrato.speedAmount = values[start + 6];
	vibrato.amplitudeAmount = values[start + 7];
	return vibrato;
}

// A multi patch that was never programmed holds any number: single patch 127,
// zone limits in the wrong order... The synthesizer sends it all the same. Never
// use one of these values before checking it.
// RQ-SYX-007, DEC-SYX-003
static void checkMulti(MultiPatch& multi) {
	std::vector<std::string>& problems = multi.problems;
	int number = 1;
	for (const MultiVoice& voice : multi.voices) {
		const std::string name = "voice " + std::to_string(number);
		checkValue(problems, name + " transpose", voice.transpose, TRANSPOSE_MIN, TRANSPOSE_MAX);
		checkValue(problems, name + " volume", voice.volume, 0, LEVEL_MAX);
		checkCode(problems, name + " pan", voice.pan, PAN_POSITIONS);
		if (voice.source.kind == SourceKind::Invalid) {
			problems.push_back(name + " source " + std::to_string(voice.sourceValue));
		}
		checkValue(problems, name + " detune", voice.detune, DETUNE_MIN, DETUNE_MAX);
		checkValue(problems, name + " single patch", voice.singlePatch, 0, PROGRAM_MAX);
		number++;
	}

	checkValue(problems, "vibrato speed", multi.vibrato.speed, 0, LEVEL_MAX);
	checkValue(problems, "vibrato lag", multi.vibrato.lag, 0, 1);
	checkCode(problems, "vibrato wave", multi.vibrato.wave, VIBRATO_WAVES);
	checkValue(problems, "vibrato amplitude", multi.vibrato.amplitude, 0, LEVEL_MAX);
	checkCode(problems, "vibrato speed source", multi.vibrato.speedSource, VIBRATO_SOURCES);
	checkCode(problems, "vibrato amplitude source", multi.vibrato.amplitudeSource, VIBRATO_SOURCES);
	checkValue(problems, "vibrato speed amount", multi.vibrato.speedAmount, 0, LEVEL_MAX);
	checkValue(problems, "vibrato amplitude amount", multi.vibrato.amplitudeAmount, 0, LEVEL_MAX);

	number = 1;
	for (const MultiZone& zone : multi.zones) {
		const std::string name = "zone " + std::to_string(number);
		checkValue(problems, name + " input", zone.input, 0, ZONE_INPUT_OMNI);
		checkValue(problems, name + " low limit", zone.lowNote, 0, NOTE_MAX);
		checkValue(problems, name + " high limit", zone.highNote, 0, NOTE_MAX);
		checkCode(problems, name + " mode", zone.mode, ZONE_MODES);
		if (zone.lowNote > zone.highNote) {
			problems.push_back(name + " low limit above the high one");
		}
		number++;
	}
	checkName(problems, multi.name);
}

// Reads the 58 values of a multi patch of the Xpander. This layout was measured:
// each setting was changed on the panel of an Xpander, then found in its dump.
//
// The values are not stored voice after voice. All the transposes come first,
// then all the volumes, and so on. EXAMPLE, after F0 10 02 01 01 <program>:
//   01 00  02 00  03 00  7F 01  7E 01  7D 01   transpose of voices 1 to 6:
//                                              +1 +2 +3 -1 -2 -3
//   0B 00  0C 00  0D 00  0E 00  0F 00  10 00   volume of voices 1 to 6:
//                                              11 12 13 14 15 16
// RQ-SYX-005, DEC-SYX-001
static MultiPatch decodeXpanderMulti(int program, const std::vector<int>& values) {
	MultiPatch multi;
	multi.synth = Synth::Xpander;
	multi.program = program;

	for (int i = 0; i < 6; i++) {
		MultiVoice voice;
		voice.transpose = toSigned(values[0 + i]);	// values 0 to 5
		voice.volume = values[6 + i];				// values 6 to 11
		voice.pan = values[12 + i];					// values 12 to 17
		voice.sourceValue = values[26 + i];			// values 26 to 31
		voice.source = decodeSource(multi.synth, voice.sourceValue);
		voice.singlePatch = values[44 + i];			// values 44 to 49
		voice.detune = 0;							// not in the dump
		multi.voices.push_back(voice);
	}

	multi.vibrato = decodeVibrato(values, 18);		// values 18 to 25

	for (int i = 0; i < 3; i++) {
		MultiZone zone;
		zone.input = values[32 + i];				// values 32 to 34
		zone.lowNote = values[35 + 2 * i];			// values 35 to 40: low and high of
		zone.highNote = values[36 + 2 * i];			// zone 1, then of zone 2, of zone 3
		zone.mode = values[41 + i];					// values 41 to 43
		zone.options = 0;							// not in the dump
		multi.zones.push_back(zone);
	}

	multi.name = readName(values, 50);				// values 50 to 57
	checkMulti(multi);
	return multi;
}

// Reads the 118 values of a multi patch of the Matrix-12.
//
// WARNING: THIS LAYOUT WAS NEVER CHECKED ON AN INSTRUMENT. It fits the ranges of
// the values of the 100 multi patches of one .syx file of unknown origin.
// Values 0 to 97 come from an untested structure of the original specification.
// That structure did not have the single patches: their place, and the place of
// the name, were read in the file.
// RQ-SYX-006, DEC-SYX-004
static MultiPatch decodeMatrix12Multi(int program, const std::vector<int>& values) {
	MultiPatch multi;
	multi.synth = Synth::Matrix12;
	multi.program = program;

	// Two banks of 6 voices, 30 values each. Inside a bank, all the transposes come
	// first, then all the volumes, and so on.
	for (int i = 0; i < 12; i++) {
		const int bank = i / 6;			// 0 for voices 1 to 6, 1 for voices 7 to 12
		const int placeInBank = i % 6;
		const int start = 30 * bank + placeInBank;
		MultiVoice voice;
		voice.transpose = toSigned(values[start]);
		voice.volume = values[start + 6];
		voice.pan = values[start + 12];
		voice.detune = toSigned(values[start + 18]);
		voice.sourceValue = values[start + 24];
		voice.source = decodeSource(multi.synth, voice.sourceValue);
		voice.singlePatch = values[98 + i];		// values 98 to 109
		multi.voices.push_back(voice);
	}

	multi.vibrato = decodeVibrato(values, 60);		// values 60 to 67

	// Values 68 to 97: six zones, 5 values each
	for (int i = 0; i < 6; i++) {
		const int start = 68 + 5 * i;
		MultiZone zone;
		zone.input = values[start];
		zone.lowNote = values[start + 1];
		zone.highNote = values[start + 2];
		zone.mode = values[start + 3];
		zone.options = values[start + 4];
		multi.zones.push_back(zone);
	}

	multi.name = readName(values, 110);				// values 110 to 117
	checkMulti(multi);
	return multi;
}

//============================================================================
// 4. MESSAGES OF A FILE
//============================================================================

// A system exclusive message, from its F0 to its last data byte. The final F7 is
// not kept, only the fact that it was there.
// RQ-SYX-001
struct Message {
	int offset;		// place of the F0 in the file
	std::vector<unsigned char> bytes;
	bool hasEnd;	// false if the F7 is missing: the message was cut
};

// Decides what a message is, by its first bytes, and stores the result in "file".
// Nothing is decoded before the size is checked: thus the functions above never
// read past the end of the values.
// RQ-SYX-002, RQ-SYX-008, RQ-SYX-009, RQ-SYX-011, RQ-CLN-001, RQ-CLN-002, RQ-CLN-003, DEC-SYX-002, DEC-CLN-001
static void decodeMessage(const Message& message, SysExFile& file) {
	const std::vector<unsigned char>& bytes = message.bytes;
	int length = static_cast<int>(bytes.size());
	if (message.hasEnd) {
		length = length + 1;	// counts the F7
	}
	const std::string place = " at byte " + std::to_string(message.offset) + ": " + std::to_string(length) + " bytes";

	// Is it a patch, and which one?
	// The device number is 02 for both synthesizers, with one exception: the multi
	// patch of a Matrix-12 has 04. This is how we tell it from an Xpander.
	std::string description;
	int valueCount = 0;
	if (bytes.size() >= 6 && bytes[1] == 0x10 && bytes[3] == 0x01) {
		const int device = bytes[2];
		const int type = bytes[4];
		if (device == 0x02 && type == 0x00) {
			description = "single patch";
			valueCount = SINGLE_VALUE_COUNT;
		}
		else if (device == 0x02 && type == 0x01) {
			description = "Xpander multi patch";
			valueCount = XPANDER_MULTI_VALUE_COUNT;
		}
		else if (device == 0x04 && type == 0x01) {
			description = "Matrix-12 multi patch";
			valueCount = MATRIX12_MULTI_VALUE_COUNT;
		}
	}

	// Not a patch: only count it
	if (valueCount == 0) {
		if (!message.hasEnd) {
			file.truncated.push_back("message" + place + ", no end");
		}
		else if (bytes.size() > 1 && bytes[1] == 0x10) {
			file.otherOberheimCount++;
		}
		else {
			file.otherMakerCount++;
		}
		return;
	}

	// A patch of another size than the known one: do not guess its layout
	const int program = bytes[5];
	const int expectedLength = 6 + 2 * valueCount + 1;
	const int lengthWithEnd = static_cast<int>(bytes.size()) + 1;
	if (lengthWithEnd != expectedLength) {
		description += " " + std::to_string(program) + place + ", " + std::to_string(expectedLength) + " expected";
		if (message.hasEnd) {
			file.undecoded.push_back({description, readValues(bytes)});
		}
		else {
			file.truncated.push_back(description);
		}
		return;
	}

	// All the values are there, even if the F7 is missing
	if (!message.hasEnd) {
		file.missingEndCount++;
	}
	file.patchDumps.insert(file.patchDumps.end(), bytes.begin(), bytes.end());
	file.patchDumps.push_back(0xF7);	// "bytes" never has it
	const std::vector<int> values = readValues(bytes);
	if (valueCount == SINGLE_VALUE_COUNT) {
		file.singles.push_back(decodeSingle(program, values));
	}
	else if (valueCount == XPANDER_MULTI_VALUE_COUNT) {
		file.multis.push_back(decodeXpanderMulti(program, values));
	}
	else {
		file.multis.push_back(decodeMatrix12Multi(program, values));
	}
}

// Cuts the file into messages: from F0 to F7. Two special cases:
// - the bytes F8 to FF (clock...) may come in the middle of a message: skip them;
// - any other byte above 7F means that the end of the message is missing.
// RQ-SYX-001, RQ-SYX-011
SysExFile decodeFile(const std::vector<unsigned char>& bytes) {
	SysExFile file;
	file.byteCount = static_cast<int>(bytes.size());

	std::vector<Message> messages;
	bool isInMessage = false;
	for (int i = 0; i < file.byteCount; i++) {
		const unsigned char byte = bytes[i];
		if (byte == 0xF0) {
			Message message;
			message.offset = i;
			message.bytes.push_back(byte);
			message.hasEnd = false;
			messages.push_back(message);
			isInMessage = true;
		}
		else if (isInMessage && byte == 0xF7) {
			messages.back().hasEnd = true;
			isInMessage = false;
		}
		else if (isInMessage && byte <= 0x7F) {
			messages.back().bytes.push_back(byte);
		}
		else {
			file.strayByteCount++;
			if (byte < 0xF8) {
				isInMessage = false;
			}
		}
	}

	file.messageCount = static_cast<int>(messages.size());
	for (const Message& message : messages) {
		decodeMessage(message, file);
	}
	return file;
}

// RQ-SYX-010
const SinglePatch* findSingle(const SysExFile& file, int program) {
	const SinglePatch* found = nullptr;
	for (const SinglePatch& single : file.singles) {
		if (single.program == program) {
			found = &single;	// keep looking: the last one wins
		}
	}
	return found;
}
