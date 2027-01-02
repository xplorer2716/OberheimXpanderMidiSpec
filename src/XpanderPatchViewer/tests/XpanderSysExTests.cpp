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
// TESTS OF THE DECODING
//
//   XpanderSysExTests [BACKUP]
//
// BACKUP is the whole memory of an Xpander (100 single then 100 multi patches).
// It is not in the repository: without it, its test is skipped.
//
// Each test builds or loads some bytes, decodes them, and compares the result
// with what is expected. check() counts the failures. Start with testWitness():
// it is the one that proves the format of the multi patch.
//
// Tests FTR-SYX-001, FTR-ANA-001, FTR-CON-001, FTR-WEB-001, FTR-CLN-001
//============================================================================

#include "HtmlExport.h"
#include "PatchAnalysis.h"
#include "PatchPrinter.h"
#include "XpanderSysEx.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

typedef std::vector<unsigned char> Bytes;

//============================================================================
// Tools
//============================================================================

static int checkCount = 0;
static int failureCount = 0;

// Tests RQ-BLD-003
static void check(bool isRight, const std::string& what) {
	checkCount++;
	if (!isRight) {
		failureCount++;
		std::printf("FAILED: %s\n", what.c_str());
	}
}

// Compares two numbers, and shows both if they differ
// Tests RQ-BLD-003
static void checkEqual(int found, int expected, const std::string& what) {
	check(found == expected, what + ": " + std::to_string(found) + ", expected " + std::to_string(expected));
}

// Tests RQ-SYX-001
static Bytes loadFile(const std::string& fileName) {
	Bytes bytes;
	std::ifstream stream(fileName, std::ios::binary);
	check(stream.is_open(), "cannot open " + fileName);
	char character;
	while (stream.get(character)) {
		bytes.push_back(static_cast<unsigned char>(character));
	}
	return bytes;
}

// Tests RQ-SYX-001
static void append(Bytes& bytes, const Bytes& more) {
	for (unsigned char byte : more) {
		bytes.push_back(byte);
	}
}

// The first bytes of a message
// Tests RQ-SYX-008
static Bytes firstBytes(const Bytes& bytes, int count) {
	Bytes result;
	for (int i = 0; i < count; i++) {
		result.push_back(bytes[i]);
	}
	return result;
}

// The reverse of the decoding: each value from 0 to 255 makes two bytes
// Tests RQ-SYX-003
static Bytes makeDump(int device, int type, int program, const std::vector<int>& values) {
	Bytes bytes = {0xF0, 0x10};
	bytes.push_back(static_cast<unsigned char>(device));
	bytes.push_back(0x01);
	bytes.push_back(static_cast<unsigned char>(type));
	bytes.push_back(static_cast<unsigned char>(program));
	for (int value : values) {
		bytes.push_back(static_cast<unsigned char>(value % 128));
		bytes.push_back(static_cast<unsigned char>(value / 128));
	}
	bytes.push_back(0xF7);
	return bytes;
}

// Tests RQ-SYX-004
static std::vector<int> makeSingleValues() {
	std::vector<int> values(SINGLE_VALUE_COUNT, 1);
	for (int i = 188; i < 196; i++) {
		values[i] = 'A';
	}
	return values;
}

// Tests RQ-CON-001, RQ-CON-002
static bool contains(const std::string& text, const std::string& part) {
	return text.find(part) != std::string::npos;
}

// Everything the viewer can display, as one text. It is written to a file, then
// read again.
// Tests RQ-CON-001, RQ-CON-002, RQ-CON-003, RQ-CON-004, RQ-CON-005
static std::string displayText(const SysExFile& file, bool useColours) {
	const char* const fileName = "XpanderSysExTests.tmp";
	Output output;
	output.file = std::fopen(fileName, "wb");
	output.useColours = useColours;
	if (output.file == nullptr) {
		check(false, "cannot write the temporary file");
		return "";
	}
	printList(output, file);
	for (const MultiPatch& multi : file.multis) {
		printMulti(output, multi, file);
	}
	for (const SinglePatch& single : file.singles) {
		printSingle(output, single);
	}
	printUndecoded(output, file);
	printSynthesis(output, file);
	std::fclose(output.file);

	std::string text;
	for (unsigned char byte : loadFile(fileName)) {
		text += static_cast<char>(byte);
	}
	std::remove(fileName);
	return text;
}

// Displays a file, whatever it holds. No line may be wider than the display, and
// no character may disturb a console.
// Tests RQ-CON-006, RQ-CON-009
static std::string display(const SysExFile& file) {
	const std::string text = displayText(file, false);
	bool isPlain = true;
	int width = 0;
	int greatestWidth = 0;
	for (char character : text) {
		if (character == '\n') {
			width = 0;
			continue;
		}
		if (character < ' ' || character > '~') {
			isPlain = false;
		}
		width++;
		if (width > greatestWidth) {
			greatestWidth = width;
		}
	}
	check(isPlain, "the display holds only plain characters");
	check(greatestWidth <= DISPLAY_WIDTH, "a line is too wide: " + std::to_string(greatestWidth));
	return text;
}

//============================================================================
// Xpander multi patch: two patches set by hand on the panel of an Xpander, one
// setting after the other, then read in its memory. The expected values are those
// that were written down in front of the instrument.
//============================================================================

// Tests RQ-SYX-005, RQ-SYX-006
static void checkSource(const VoiceSource& source, SourceKind kind, int number, const std::string& what) {
	check(source.kind == kind, what + " kind");
	checkEqual(source.number, number, what + " number");
}

// What is the same in the two patches
// Tests RQ-SYX-005
static void checkWitness(const SysExFile& file) {
	checkEqual(static_cast<int>(file.multis.size()), 1, "number of multi patches");
	if (file.multis.size() != 1) {
		return;
	}
	const MultiPatch& multi = file.multis[0];
	check(multi.synth == Synth::Xpander, "the synthesizer is an Xpander");
	check(multi.problems.empty(), "no problem");
	checkEqual(static_cast<int>(multi.voices.size()), 6, "number of voices");
	checkEqual(static_cast<int>(multi.zones.size()), 3, "number of zones");

	const int transposes[] = {1, 2, 3, -1, -2, -3};
	const int singles[] = {1, 22, 23, 24, 25, 26};
	for (int i = 0; i < 6; i++) {
		const std::string voice = "voice " + std::to_string(i + 1);
		checkEqual(multi.voices[i].transpose, transposes[i], voice + " transpose");
		checkEqual(multi.voices[i].volume, 11 + i, voice + " volume");
		checkEqual(multi.voices[i].singlePatch, singles[i], voice + " single patch");
		checkEqual(multi.voices[i].detune, 0, voice + " detune");
	}
	checkSource(multi.voices[0].source, SourceKind::Zone, 1, "source of voice 1");
	checkSource(multi.voices[1].source, SourceKind::Zone, 3, "source of voice 2");
	checkSource(multi.voices[2].source, SourceKind::ControlVoltage, 1, "source of voice 3");
	checkSource(multi.voices[3].source, SourceKind::ControlVoltage, 6, "source of voice 4");
	checkSource(multi.voices[4].source, SourceKind::MidiChannel, 1, "source of voice 5");
	checkSource(multi.voices[5].source, SourceKind::MidiChannel, 16, "source of voice 6");

	checkEqual(multi.vibrato.speed, 41, "vibrato speed");
	checkEqual(multi.vibrato.lag, 1, "vibrato lag");
	checkEqual(multi.vibrato.amplitude, 42, "vibrato amplitude");
	check(nameOf(VIBRATO_SOURCES, multi.vibrato.speedSource) == "LEV2", "vibrato speed source");
	check(nameOf(VIBRATO_SOURCES, multi.vibrato.amplitudeSource) == "PED2", "vibrato amplitude source");
	checkEqual(multi.vibrato.speedAmount, 20, "vibrato speed amount");
	checkEqual(multi.vibrato.amplitudeAmount, 30, "vibrato amplitude amount");

	checkEqual(multi.zones[0].input, 0, "zone 1 input, MIDI channel 1");
	checkEqual(multi.zones[1].input, 4, "zone 2 input, MIDI channel 5");
	checkEqual(multi.zones[2].input, ZONE_INPUT_OMNI, "zone 3 input, OMNI");
	for (int i = 0; i < 3; i++) {
		checkEqual(multi.zones[i].lowNote, 30 + 20 * i, "zone low limit");
		checkEqual(multi.zones[i].highNote, 40 + 20 * i, "zone high limit");
	}

	const std::string text = display(file);
	check(contains(text, "for Xpander"), "the display says Xpander");
	check(contains(text, "not in this file"), "the display says that the single patches are missing");
}

// What differs: pan, vibrato wave, zone modes, name
// Tests RQ-SYX-005
static void checkWitnessNames(const SysExFile& file, int program, const std::string& name, const std::string& wave,
							  const std::vector<std::string>& pans, const std::vector<std::string>& modes) {
	if (file.multis.size() != 1) {
		return;	// already counted as a failure
	}
	const MultiPatch& multi = file.multis[0];
	checkEqual(multi.program, program, "program");
	check(multi.name == name, "name " + name);
	check(nameOf(VIBRATO_WAVES, multi.vibrato.wave) == wave, "vibrato wave " + wave);
	for (int i = 0; i < 6; i++) {
		check(nameOf(PAN_POSITIONS, multi.voices[i].pan) == pans[i], "pan " + pans[i]);
	}
	for (int i = 0; i < 3; i++) {
		check(nameOf(ZONE_MODES, multi.zones[i].mode) == modes[i], "zone mode " + modes[i]);
	}
}

// Tests RQ-SYX-005
static void testWitness() {
	const std::string folder = TEST_DATA_DIR;
	const SysExFile first = decodeFile(loadFile(folder + "/xpander-multi-witness-m01.syx"));
	checkWitness(first);
	checkWitnessNames(first, 1, "ABCDEFGH", "SQUARE",
		{"LEFT", "LF2", "LF1", "MID", "RT1", "RT2"}, {"ROTATE", "ROTATE", "ROTATE"});

	const SysExFile second = decodeFile(loadFile(folder + "/xpander-multi-witness-m02.syx"));
	checkWitness(second);
	checkWitnessNames(second, 2, "ABCDEFG2", "NOISE",
		{"RIGHT", "DIR", "DIR", "MID", "RT1", "RT2"}, {"REASSIGN", "RESET", "UNI-LAST"});
}

//============================================================================
// Single patch
//============================================================================

// Tests RQ-SYX-004, RQ-CON-001
static void testSingle() {
	std::vector<int> values = makeSingleValues();
	values[1] = 225;	// VCO 1 detune: 225 - 256 = -31
	values[14] = 14;	// VCF mode, the last one
	values[195] = 'Z';	// last character of the name
	values[128] = 26;	// modulation 1: LEV2, quantized (128), negative (64), 52, LAG_SPD
	values[129] = 128 + 64 + 52;
	values[130] = 46;
	values[131] = 31;	// modulation 2: this source does not exist, so it is not used
	const SysExFile file = decodeFile(makeDump(0x02, 0x00, 42, values));
	checkEqual(static_cast<int>(file.singles.size()), 1, "number of single patches");
	if (file.singles.size() != 1) {
		return;
	}
	const SinglePatch& patch = file.singles[0];
	checkEqual(patch.program, 42, "program");
	check(patch.name == "AAAAAAAZ", "name");
	check(patch.problems.empty(), "no problem");
	checkEqual(patch.vcos[0].detune, -31, "detune");
	checkEqual(patch.vcf.mode, 14, "VCF mode");
	check(patch.modulations[0].isUsed, "modulation 1 is used");
	checkEqual(patch.modulations[0].source, 26, "modulation source");
	checkEqual(patch.modulations[0].amount, -52, "modulation amount");
	check(patch.modulations[0].isQuantized, "modulation quantized");
	checkEqual(patch.modulations[0].destination, 46, "modulation destination");
	check(!patch.modulations[1].isUsed, "modulation 2 is not used");

	const std::string text = display(file);
	check(contains(text, "LEV2 > LAG_SPD   -52 QUANT"), "the modulation is displayed");
	check(contains(text, "Xpander or Matrix-12"), "the synthesizer is not guessed");
}

// All the values at 255: no list of names may be read after its end
// Tests RQ-SYX-007, RQ-SYX-011, RQ-CON-007
static void testValuesOutOfRange() {
	const std::vector<int> values(SINGLE_VALUE_COUNT, 255);
	const SysExFile file = decodeFile(makeDump(0x02, 0x00, 127, values));
	checkEqual(static_cast<int>(file.singles.size()), 1, "number of single patches");
	if (file.singles.size() == 1) {
		check(!file.singles[0].problems.empty(), "the problems are found");
	}
	check(contains(display(file), "?255"), "the value is shown with a question mark");
}

// Only bit 0 of the second byte counts: 2A 7E is 42, as 2A 00
// Tests RQ-SYX-003
static void testUnusedBits() {
	Bytes bytes = makeDump(0x02, 0x00, 1, makeSingleValues());
	bytes[6] = 0x2A;
	bytes[7] = 0x7E;
	bytes[8] = 0x7F;
	bytes[9] = 0x01;
	const SysExFile file = decodeFile(bytes);
	checkEqual(static_cast<int>(file.singles.size()), 1, "number of single patches");
	if (file.singles.size() == 1) {
		checkEqual(file.singles[0].vcos[0].frequency, 42, "unused bits");
		checkEqual(file.singles[0].vcos[0].detune, -1, "7F 01 is 255, thus -1");
	}
}

// A name must not send commands to the console
// Tests RQ-CON-006
static void testUnsafeName() {
	std::vector<int> values = makeSingleValues();
	values[188] = 0x1B;	// escape
	values[189] = '[';
	values[190] = 200;
	const SysExFile file = decodeFile(makeDump(0x02, 0x00, 1, values));
	check(file.singles.size() == 1 && !file.singles[0].problems.empty(), "the name is a problem");
	check(contains(display(file), "\".[.AAAAA\""), "the characters are replaced by dots");
}

//============================================================================
// Matrix-12 multi patch. Nothing was checked on an instrument: this only checks
// that the program follows the layout, not that this layout is right.
//============================================================================

// Tests RQ-SYX-006
static std::vector<int> makeMatrix12Values() {
	std::vector<int> values;
	for (int bank = 0; bank < 2; bank++) {
		const int transposes[] = {220, 232, 244, 0, 12, 24};	// -36 -24 -12 0 +12 +24
		const int detunes[] = {225, 237, 249, 5, 17, 29};		// -31 -19 -7 +5 +17 +29
		for (int i = 0; i < 6; i++) { values.push_back(transposes[i]); }
		for (int i = 0; i < 6; i++) { values.push_back(20 + 10 * bank + i); }	// volume
		for (int i = 0; i < 6; i++) { values.push_back(2 + i); }				// pan, up to OFF
		for (int i = 0; i < 6; i++) { values.push_back(detunes[i]); }
		for (int i = 0; i < 6; i++) {	// zone 1 for the first bank, then MIDI channels 11 to 16
			values.push_back(bank == 0 ? 0 : 16 + i);
		}
	}
	const int vibrato[] = {41, 0, 2, 42, 0, 2, 0, 30};
	for (int value : vibrato) {
		values.push_back(value);
	}
	for (int zone = 0; zone < 6; zone++) {
		values.push_back(zone);				// input
		values.push_back(10 * zone);		// low limit
		values.push_back(10 * zone + 9);	// high limit
		values.push_back(zone);				// mode
		values.push_back(19);				// options
	}
	for (int voice = 0; voice < 12; voice++) {
		values.push_back(88 + voice);		// single patch, 88 to 99
	}
	for (char character : std::string("M12 TEST")) {
		values.push_back(character);
	}
	return values;
}

// Tests RQ-SYX-006, RQ-SYX-008, RQ-CON-002, RQ-CON-005
static void testMatrix12() {
	std::vector<int> values = makeMatrix12Values();
	checkEqual(static_cast<int>(values.size()), MATRIX12_MULTI_VALUE_COUNT, "number of values");
	const SysExFile file = decodeFile(makeDump(0x04, 0x01, 7, values));
	checkEqual(static_cast<int>(file.multis.size()), 1, "number of multi patches");
	if (file.multis.size() != 1) {
		return;
	}
	const MultiPatch& multi = file.multis[0];
	check(multi.synth == Synth::Matrix12, "the synthesizer is a Matrix-12");
	check(multi.problems.empty(), "no problem");
	check(multi.name == "M12 TEST", "name");
	checkEqual(static_cast<int>(multi.voices.size()), 12, "number of voices");
	checkEqual(multi.voices[0].transpose, -36, "voice 1 transpose");
	checkEqual(multi.voices[11].transpose, 24, "voice 12 transpose");
	checkEqual(multi.voices[6].volume, 30, "voice 7 volume");
	checkEqual(multi.voices[5].pan, PAN_OUT_OF_MIX, "voice 6 pan");
	checkEqual(multi.voices[6].detune, -31, "voice 7 detune");
	checkEqual(multi.voices[0].singlePatch, 88, "voice 1 single patch");
	checkEqual(multi.voices[11].singlePatch, 99, "voice 12 single patch");
	checkSource(multi.voices[11].source, SourceKind::MidiChannel, 16, "source of voice 12");
	checkEqual(static_cast<int>(multi.zones.size()), 6, "number of zones");
	checkEqual(multi.zones[5].lowNote, 50, "zone 6 low limit");
	checkEqual(multi.zones[5].options, 19, "zone 6 options");
	const std::string text = display(file);
	check(contains(text, "for Matrix-12"), "the display says Matrix-12");
	check(contains(text, "UNVERIFIED LAYOUT"), "the display warns");
	check(contains(text, "OFF (out of the mix)"), "the last pan position is OFF");

	// A dump of another size must be shown as it is, not decoded
	for (int i = 0; i < 12; i++) {
		values.push_back(5);
	}
	const SysExFile longer = decodeFile(makeDump(0x04, 0x01, 7, values));
	check(longer.multis.empty(), "another size is not decoded");
	checkEqual(static_cast<int>(longer.undecoded.size()), 1, "another size is kept");
	if (longer.undecoded.size() == 1) {
		check(longer.undecoded[0].values == values, "the values are kept");
	}
	check(contains(display(longer), "267 bytes, 243 expected"), "the sizes are displayed");
}

//============================================================================
// Other messages, damaged files
//============================================================================

// Tests RQ-SYX-001, RQ-SYX-008, RQ-SYX-009, RQ-CLN-001, RQ-CLN-002, RQ-CLN-003
static void testOtherMessages() {
	const Bytes single = makeDump(0x02, 0x00, 5, makeSingleValues());
	Bytes bytes = {0x00, 0x42};									// 2 bytes outside of any message
	append(bytes, {0xF0, 0x43, 0x10, 0x01, 0xF7});				// another maker
	append(bytes, {0xF0, 0x10, 0x02, 0x0B, 0x60, 0x00, 0xF7});	// Oberheim, a page select
	append(bytes, {0xF0, 0xF7});								// empty message
	append(bytes, single);										// patch 1
	append(bytes, {0xC0, 0x05});								// a program change, 2 bytes
	append(bytes, firstBytes(single, 100));						// patch 2, with a clock inside
	bytes.push_back(0xF8);
	for (std::size_t i = 100; i < single.size(); i++) {
		bytes.push_back(single[i]);
	}
	append(bytes, firstBytes(single, 50));						// cut
	append(bytes, makeDump(0x02, 0x01, 9, std::vector<int>(60, 1)));	// wrong size
	append(bytes, firstBytes(single, 398));						// patch 3, without its F7

	const SysExFile file = decodeFile(bytes);
	checkEqual(static_cast<int>(file.singles.size()), 3, "single patches");
	checkEqual(static_cast<int>(file.multis.size()), 0, "multi patches");
	checkEqual(file.messageCount, 8, "messages");
	checkEqual(file.otherMakerCount, 2, "messages of other makers");
	checkEqual(file.otherOberheimCount, 1, "other Oberheim messages");
	checkEqual(static_cast<int>(file.truncated.size()), 1, "truncated messages");
	checkEqual(static_cast<int>(file.undecoded.size()), 1, "messages of a wrong size");
	checkEqual(file.missingEndCount, 1, "missing F7");
	checkEqual(file.strayByteCount, 5, "bytes outside of the messages");
	display(file);

	// Only the three patches are kept: without the clock, and with the missing F7
	Bytes expected = single;
	append(expected, single);
	append(expected, single);
	check(file.patchDumps == expected, "the clean file holds the patches only");

	const SysExFile empty = decodeFile({});
	check(empty.patchDumps.empty(), "no patch to keep in an empty file");
	checkEqual(empty.messageCount, 0, "empty file");
	display(empty);
}

// The program must never fail, whatever the file holds: first a file cut at every
// place, then a file where 20 bytes are replaced by any value, 300 times.
// Tests RQ-SYX-011, RQ-CLN-001, RQ-CLN-002
static void testDamagedFiles() {
	Bytes bytes = loadFile(std::string(TEST_DATA_DIR) + "/xpander-multi-witness-m01.syx");
	append(bytes, makeDump(0x02, 0x00, 5, makeSingleValues()));
	append(bytes, makeDump(0x04, 0x01, 7, makeMatrix12Values()));
	const int size = static_cast<int>(bytes.size());

	for (int length = 0; length < size; length++) {
		const SysExFile file = decodeFile(firstBytes(bytes, length));
		check(file.singles.size() + file.multis.size() <= 3, "no more patches than in the whole file");
		display(file);
	}

	std::srand(1);	// always the same series of numbers
	for (int round = 0; round < 300; round++) {
		Bytes damaged = bytes;
		for (int i = 0; i < 20; i++) {
			damaged[std::rand() % size] = static_cast<unsigned char>(std::rand() % 256);
		}
		const SysExFile file = decodeFile(damaged);
		display(file);
		toJson(file, "damaged");

		// Once clean, a file has the same patches and nothing left to remove
		const SysExFile clean = decodeFile(file.patchDumps);
		check(clean.patchDumps == file.patchDumps, "cleaning twice changes nothing");
		check(clean.singles.size() == file.singles.size() && clean.multis.size() == file.multis.size(),
			"the clean file has all the patches");
		checkEqual(clean.messageCount, static_cast<int>(clean.singles.size() + clean.multis.size()),
			"the clean file has no other message");
		checkEqual(clean.strayByteCount, 0, "the clean file has no byte outside of the messages");
	}
}

//============================================================================
// Meaning of a multi patch, display
//============================================================================

// Tests RQ-ANA-001, RQ-ANA-002
static void testAnalysis() {
	// From the first witness: change what plays the voices, and the zones
	SysExFile file = decodeFile(loadFile(std::string(TEST_DATA_DIR) + "/xpander-multi-witness-m01.syx"));
	if (file.multis.size() != 1) {
		return;
	}
	MultiPatch& multi = file.multis[0];
	multi.voices[0].sourceValue = 0;	// voices 1 and 2: zone 1
	multi.voices[0].source = {SourceKind::Zone, 1};
	multi.voices[1].sourceValue = 0;
	multi.voices[1].source = {SourceKind::Zone, 1};
	multi.voices[2].sourceValue = 1;	// voice 3: zone 2
	multi.voices[2].source = {SourceKind::Zone, 2};
	multi.voices[3].sourceValue = 3;	// voice 4: CV 1
	multi.voices[3].source = {SourceKind::ControlVoltage, 1};
	multi.voices[4].sourceValue = 9;	// voices 5 and 6: MIDI channel 1
	multi.voices[4].source = {SourceKind::MidiChannel, 1};
	multi.voices[5].sourceValue = 9;
	multi.voices[5].source = {SourceKind::MidiChannel, 1};
	multi.zones[0].input = 0;			// zones 1 and 2: MIDI channel 1, split at note 60
	multi.zones[0].lowNote = 0;
	multi.zones[0].highNote = 59;
	multi.zones[1].input = 0;
	multi.zones[1].lowNote = 60;
	multi.zones[1].highNote = 127;

	const std::vector<Part> parts = findParts(multi);
	checkEqual(static_cast<int>(parts.size()), 4, "number of parts");
	if (parts.size() != 4) {
		return;
	}
	check(parts[0].voices == std::vector<int>({1, 2}), "voices of zone 1");
	check(parts[3].voices == std::vector<int>({5, 6}), "voices of MIDI channel 1");

	const std::vector<Relation> relations = findRelations(parts);
	checkEqual(static_cast<int>(relations.size()), 3, "number of relations, without the CV input");
	if (relations.size() == 3) {
		check(!relations[0].isLayer, "zone 1 and zone 2 are a split");
		check(relations[1].isLayer, "zone 1 and MIDI channel 1 are a layer");
		checkEqual(relations[1].lowNote, 0, "low note of the layer");
		checkEqual(relations[1].highNote, 59, "high note of the layer");
	}

	const std::string text = display(file);
	check(contains(text, "59 (B3)"), "name of note 59");
	check(contains(text, "60 (C4)"), "name of note 60");
	check(contains(text, "0 (C-1)"), "name of note 0");
}

// Which single patches are used
// Tests RQ-ANA-003, RQ-CON-004
static void testSingleUses() {
	Bytes bytes = loadFile(std::string(TEST_DATA_DIR) + "/xpander-multi-witness-m01.syx");
	append(bytes, makeDump(0x02, 0x00, 22, makeSingleValues()));
	append(bytes, makeDump(0x02, 0x00, 50, makeSingleValues()));
	append(bytes, makeDump(0x02, 0x00, 51, makeSingleValues()));
	append(bytes, makeDump(0x02, 0x00, 53, makeSingleValues()));
	// A multi patch that was never programmed: its numbers must not count
	append(bytes, makeDump(0x02, 0x01, 3, std::vector<int>(XPANDER_MULTI_VALUE_COUNT, 50)));
	const SysExFile file = decodeFile(bytes);
	checkEqual(static_cast<int>(file.multis.size()), 2, "number of multi patches");
	if (file.multis.size() != 2) {
		return;
	}
	check(!file.multis[1].problems.empty(), "the second multi patch is not valid");
	check(findMultisUsing(file, 22) == std::vector<int>({1}), "single patch 22 is used by multi patch 1");
	check(findMultisUsing(file, 50).empty(), "single patch 50 is not used");

	const std::string text = display(file);
	check(contains(text, "5 used but not in this file: S01 S23-S26"), "missing single patches");
	check(contains(text, "3 used by no valid multi patch: S50-S51 S53"), "unused single patches");
}

// The colours add escape sequences, from ESC to the letter m, and nothing else
// Tests RQ-CON-008
static void testColours() {
	const SysExFile file = decodeFile(loadFile(std::string(TEST_DATA_DIR) + "/xpander-multi-witness-m01.syx"));
	const std::string plain = displayText(file, false);
	const std::string coloured = displayText(file, true);
	std::string withoutColours;
	bool isInSequence = false;
	for (char character : coloured) {
		if (character == '\x1b') {
			isInSequence = true;
		}
		if (!isInSequence) {
			withoutColours += character;
		}
		if (character == 'm') {
			isInSequence = false;
		}
	}
	check(coloured != plain, "there are colours");
	check(withoutColours == plain, "the text is the same with colours");
}

// The names come from the file: they must not get out of the JSON, nor of the script
// Tests RQ-WEB-001, RQ-WEB-002, RQ-WEB-003
static void testHtml() {
	std::vector<int> values = makeSingleValues();
	const std::string name = "</A\"\\\x01 ";
	for (std::size_t i = 0; i < name.size(); i++) {
		values[188 + i] = name[i];
	}
	values[195] = 200;
	values[128] = 12;		// modulation 1: ENV1, quantized (128), negative (64), 52, VCF_FRQ
	values[129] = 128 + 64 + 52;
	values[130] = 6;
	const std::string json = toJson(decodeFile(makeDump(0x02, 0x00, 1, values)), "a<b");
	check(contains(json, "\"title\":\"a\\u003cb\""), "title in the JSON");
	check(contains(json, "\"name\":\"\\u003c/A\\u0022\\u005c\\u0001 \\u00c8\""), "name in the JSON");
	check(!contains(json, "<"), "no tag in the JSON");
	check(contains(json, "{\"source\":\"ENV1\",\"destination\":\"VCF_FRQ\",\"amount\":-52,\"quantized\":true}"),
		"modulation in the JSON");

	const std::string templateName = "XpanderSysExTests.template.tmp";
	const std::string pageName = "XpanderSysExTests.page.tmp";
	std::ofstream(templateName, std::ios::binary) << "before @PATCH_DATA@ after";
	check(writeHtml(templateName, pageName, "{}").empty(), "the page is written");
	const Bytes page = loadFile(pageName);
	check(std::string(page.begin(), page.end()) == "before {} after", "the JSON is in the page");
	std::remove(pageName.c_str());
	std::remove(templateName.c_str());
	check(!writeHtml(templateName, pageName, "{}").empty(), "a missing template is an error");
}

// Tests RQ-SYX-001, RQ-SYX-004, RQ-CLN-002
static void testBackup(const std::string& fileName) {
	const SysExFile file = decodeFile(loadFile(fileName));
	checkEqual(file.messageCount, 200, "messages of the backup");
	checkEqual(static_cast<int>(file.singles.size()), 100, "single patches of the backup");
	checkEqual(static_cast<int>(file.multis.size()), 100, "multi patches of the backup");
	checkEqual(static_cast<int>(file.undecoded.size()), 0, "messages of a wrong size in the backup");
	checkEqual(static_cast<int>(file.truncated.size()), 0, "truncated messages in the backup");
	checkEqual(file.strayByteCount, 0, "bytes outside of the messages in the backup");
	check(file.patchDumps == loadFile(fileName), "the backup is already clean");
	display(file);
}

// Tests RQ-BLD-003
int main(int argc, char* argv[]) {
	testWitness();
	testSingle();
	testValuesOutOfRange();
	testUnusedBits();
	testUnsafeName();
	testMatrix12();
	testOtherMessages();
	testDamagedFiles();
	testAnalysis();
	testSingleUses();
	testColours();
	testHtml();
	if (argc > 1) {
		testBackup(argv[1]);
	}
	else {
		std::printf("Backup: skipped, no file given\n");
	}
	std::printf("%d checks, %d failed\n", checkCount, failureCount);
	if (failureCount > 0) {
		return EXIT_FAILURE;
	}
	return EXIT_SUCCESS;
}
