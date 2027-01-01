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
// Tests of the decoding, without any test framework.
//   XpanderSysExTests [BACKUP]
// BACKUP: whole memory of an Xpander (100 single then 100 multi patches), not
// in the repository. Without it, the test of the backup is skipped.
//============================================================================

#include "PatchAnalysis.h"
#include "PatchPrinter.h"
#include "XpanderSysEx.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

namespace {

using namespace xpander;

int failureCount = 0;
int checkCount = 0;

void check(bool isRight, const char* expression, int line) {
	++checkCount;
	if (!isRight) {
		++failureCount;
		std::cerr << "FAILED line " << line << ": " << expression << "\n";
	}
}
#define CHECK(expression) check((expression), #expression, __LINE__)

//----------------------------------------------------------------------------
// Tools
//----------------------------------------------------------------------------

Bytes readFile(const std::string& fileName) {
	std::ifstream stream(fileName, std::ios::binary);
	return Bytes(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
}

Bytes makeDump(std::uint8_t device, std::uint8_t type, std::uint8_t program, const std::vector<int>& values) {
	Bytes bytes{0xF0, 0x10, device, 0x01, type, program};
	for (const int value : values) {
		bytes.push_back(static_cast<std::uint8_t>(value & 0x7F));
		bytes.push_back(static_cast<std::uint8_t>((value >> 7) & 0x01));
	}
	bytes.push_back(0xF7);
	return bytes;
}

void append(Bytes& bytes, const Bytes& more) {
	bytes.insert(bytes.end(), more.begin(), more.end());
}

// The display of a whole file. It must always be plain ASCII that fits the width.
std::string display(const SysExFile& file) {
	std::ostringstream out;
	PatchPrinter printer(out, file, false);
	printer.printList();
	for (const MultiPatch& multi : file.multis) { printer.printMulti(multi); }
	for (const SinglePatch& single : file.singles) { printer.printSingle(single); }
	printer.printUndecoded();
	printer.printSynthesis();
	const std::string text = out.str();

	std::istringstream lines(text);
	std::string line;
	bool isNarrow = true;
	bool isPlain = true;
	while (std::getline(lines, line)) {
		if (line.size() > PatchPrinter::WIDTH) {
			isNarrow = false;
			std::cerr << "too wide (" << line.size() << "): " << line << "\n";
		}
		isPlain = isPlain && std::all_of(line.begin(), line.end(),
			[](char character) { return character >= 0x20 && character <= 0x7E; });
	}
	CHECK(isNarrow);
	CHECK(isPlain);
	return text;
}

bool holds(const std::string& text, const std::string& part) {
	return text.find(part) != std::string::npos;
}

// A single patch whose 196 values are valid
std::vector<int> makeSingleValues() {
	std::vector<int> values(SINGLE_VALUE_COUNT, 1);
	std::fill(values.end() - NAME_LENGTH, values.end(), 'A');
	return values;
}

template <typename Get>
std::vector<int> valuesOf(const std::vector<MultiVoice>& voices, Get get) {
	std::vector<int> values;
	for (const MultiVoice& voice : voices) { values.push_back(get(voice)); }
	return values;
}

//----------------------------------------------------------------------------
// Tests
//----------------------------------------------------------------------------

void testUnpack() {
	CHECK(unpack(0x7F, 0x01) == 255);
	CHECK(unpack(0x00, 0x01) == 128);
	CHECK(unpack(0x2A, 0x00) == 42);
	CHECK(unpack(0x2A, 0x7E) == 42);	// bits not used
}

// The two patches set by hand on the panel of an Xpander, one parameter after
// the other, then read in its memory. The values are those written down then.
void checkWitness(const std::string& fileName, int program, const std::vector<int>& pans, int wave,
				  const std::vector<int>& modes, const std::string& name) {
	const SysExFile file = decodeFile(readFile(std::string(TEST_DATA_DIR) + "/" + fileName));
	CHECK(file.multis.size() == 1);
	if (file.multis.empty()) { return; }
	const MultiPatch& multi = file.multis.front();
	CHECK(multi.synth == Synth::Xpander);
	CHECK(multi.program == program);
	CHECK(multi.isValid());
	CHECK(multi.name == name);
	CHECK(multi.voices.size() == 6);
	CHECK(multi.zones.size() == 3);

	const auto& voices = multi.voices;
	CHECK(valuesOf(voices, [](const MultiVoice& v) { return v.transpose; }) == (std::vector<int>{1, 2, 3, -1, -2, -3}));
	CHECK(valuesOf(voices, [](const MultiVoice& v) { return v.volume; }) == (std::vector<int>{11, 12, 13, 14, 15, 16}));
	CHECK(valuesOf(voices, [](const MultiVoice& v) { return v.pan; }) == pans);
	CHECK(valuesOf(voices, [](const MultiVoice& v) { return v.singlePatch.value_or(-1); })
		== (std::vector<int>{1, 22, 23, 24, 25, 26}));
	CHECK(!voices[0].detune);

	using Kind = VoiceSource::Kind;
	const std::vector<VoiceSource> sources{{Kind::Zone, 1}, {Kind::Zone, 3}, {Kind::ControlVoltage, 1},
		{Kind::ControlVoltage, 6}, {Kind::MidiChannel, 1}, {Kind::MidiChannel, 16}};
	for (std::size_t i = 0; i < sources.size(); ++i) {
		const VoiceSource source = describeSource(Synth::Xpander, voices[i].source);
		CHECK(source.kind == sources[i].kind);
		CHECK(source.number == sources[i].number);
	}

	const Vibrato& vibrato = multi.vibrato;
	CHECK(vibrato.speed == 41);
	CHECK(vibrato.lag == 1);
	CHECK(vibrato.wave == wave);
	CHECK(vibrato.amp == 42);
	CHECK(std::string(VIBRATO_SOURCES[static_cast<std::size_t>(vibrato.speedSource)]) == "LEV2");
	CHECK(std::string(VIBRATO_SOURCES[static_cast<std::size_t>(vibrato.ampSource)]) == "PED2");
	CHECK(vibrato.speedAmount == 20);
	CHECK(vibrato.ampAmount == 30);

	CHECK(multi.zones[0].input == 0);
	CHECK(multi.zones[1].input == 4);	// channel 5
	CHECK(multi.zones[2].input == ZONE_INPUT_OMNI);
	for (std::size_t i = 0; i < multi.zones.size(); ++i) {
		const int tens = 30 + 20 * static_cast<int>(i);
		CHECK(multi.zones[i].low == tens);
		CHECK(multi.zones[i].high == tens + 10);
		CHECK(multi.zones[i].mode == modes[i]);
	}
	const std::string text = display(file);
	CHECK(holds(text, "for Xpander"));
	CHECK(holds(text, "not in this file"));
}

void testWitnesses() {
	checkWitness("xpander-multi-witness-m01.syx", 1, {0, 1, 2, 3, 4, 5}, 3, {0, 0, 0}, "ABCDEFGH");
	checkWitness("xpander-multi-witness-m02.syx", 2, {6, 7, 7, 3, 4, 5}, 5, {1, 2, 5}, "ABCDEFG2");
}

void testSingle() {
	std::vector<int> values = makeSingleValues();
	values[1] = 256 - 31;	// VCO 1 detune
	values[14] = 14;		// VCF mode
	values[195] = 'Z';		// last character of the name
	values[128] = 26;		// modulation 1: LEV2, -52, quantized, LAG_SPD
	values[129] = 0x80 | 0x40 | 52;
	values[130] = 46;
	values[131] = 31;		// modulation 2: not used
	const SysExFile file = decodeFile(makeDump(0x02, 0x00, 42, values));
	CHECK(file.singles.size() == 1);
	if (file.singles.empty()) { return; }
	const SinglePatch& patch = file.singles.front();
	CHECK(patch.program == 42);
	CHECK(patch.name == "AAAAAAAZ");
	CHECK(patch.problems.empty());
	CHECK(patch.vcos[0].detune == -31);
	CHECK(patch.vcf.mode == 14);
	CHECK(patch.modulations[0].source == 26);
	CHECK(patch.modulations[0].amount == -52);
	CHECK(patch.modulations[0].isQuantized);
	CHECK(patch.modulations[0].destination == 46);
	CHECK(!patch.modulations[1].isUsed());
	const std::string text = display(file);
	CHECK(holds(text, "LEV2 > LAG_SPD   -52 QUANT"));
	CHECK(holds(text, "Xpander or Matrix-12"));

	// Every value at its highest: no name table may be read past its end
	const SysExFile wrong = decodeFile(makeDump(0x02, 0x00, 127, std::vector<int>(SINGLE_VALUE_COUNT, 255)));
	CHECK(wrong.singles.size() == 1);
	CHECK(!wrong.singles.front().problems.empty());
	CHECK(holds(display(wrong), "?255"));
}

// No real dump exists here: this only checks the ASSUMED layout against itself
std::vector<int> makeMatrix12Values() {
	std::vector<int> values;
	const auto addVoices = [&values](int first, int step) {
		for (int i = 0; i < 6; ++i) { values.push_back((first + i * step) & 0xFF); }
	};
	for (int bank = 0; bank < 2; ++bank) {
		addVoices(-36, 12);					// transpose -36 to +24
		addVoices(20 + 10 * bank, 1);		// volume
		addVoices(2, 1);					// pan, up to OFF
		addVoices(-31, 12);					// detune
		addVoices(bank == 0 ? 0 : 16, bank);	// zone 1, then MIDI channels 11 to 16
	}
	values.insert(values.end(), {41, 0, 2, 42, 0, 2, 0, 30});	// vibrato
	for (int zone = 0; zone < 6; ++zone) {
		values.insert(values.end(), {zone, 10 * zone, 10 * zone + 9, zone, 0x13});
	}
	for (const char character : std::string("M12 TEST")) { values.push_back(character); }
	return values;
}

void testMatrix12() {
	const std::vector<int> values = makeMatrix12Values();
	CHECK(values.size() == MATRIX12_MULTI_VALUE_COUNT);
	const SysExFile file = decodeFile(makeDump(0x04, 0x01, 7, values));
	CHECK(file.multis.size() == 1);
	if (file.multis.empty()) { return; }
	const MultiPatch& multi = file.multis.front();
	CHECK(multi.synth == Synth::Matrix12);
	CHECK(multi.isValid());
	CHECK(multi.name == "M12 TEST");
	CHECK(multi.voices.size() == 12);
	CHECK(multi.voices[0].transpose == -36);
	CHECK(multi.voices[11].transpose == 24);
	CHECK(multi.voices[6].volume == 30);
	CHECK(multi.voices[5].pan == PAN_OUT_OF_MIX);
	CHECK(multi.voices[6].detune == -31);
	CHECK(!multi.voices[0].singlePatch);
	CHECK(describeSource(Synth::Matrix12, multi.voices[11].source).number == 16);
	CHECK(multi.zones.size() == 6);
	CHECK(multi.zones[5].low == 50);
	CHECK(multi.zones[5].options == 0x13);
	const std::string text = display(file);
	CHECK(holds(text, "for Matrix-12"));
	CHECK(holds(text, "UNVERIFIED LAYOUT"));
	CHECK(holds(text, "OFF, out of the mix"));

	// Another size, for instance with the single patches: shown, not decoded
	std::vector<int> longer = values;
	longer.insert(longer.end(), 12, 5);
	const SysExFile other = decodeFile(makeDump(0x04, 0x01, 7, longer));
	CHECK(other.multis.empty());
	CHECK(other.undecoded.size() == 1);
	CHECK(other.undecoded.front().values == longer);
	CHECK(holds(display(other), "243 bytes, 219 expected"));
}

void testOtherContent() {
	const Bytes single = makeDump(0x02, 0x00, 5, makeSingleValues());
	Bytes bytes{0x00, 0x42};								// stray
	append(bytes, {0xF0, 0x43, 0x10, 0x01, 0xF7});			// another maker
	append(bytes, {0xF0, 0x10, 0x02, 0x0B, 0x60, 0x00, 0xF7});	// page select
	append(bytes, {0xF0, 0xF7});							// empty
	append(bytes, single);
	append(bytes, {0xC0, 0x05});							// program change
	Bytes clocked = single;
	clocked.insert(clocked.begin() + 100, 0xF8);			// MIDI clock inside a dump
	append(bytes, clocked);
	append(bytes, Bytes(single.begin(), single.begin() + 50));	// truncated, then another message
	append(bytes, makeDump(0x02, 0x01, 9, std::vector<int>(60, 1)));	// wrong size
	append(bytes, Bytes(single.begin(), single.end() - 1));	// only F7 is missing
	const SysExFile file = decodeFile(bytes);
	CHECK(file.singles.size() == 3);
	CHECK(file.multis.empty());
	CHECK(file.messageCount == 8);
	CHECK(file.foreignMessages == 2);
	CHECK(file.otherOberheimMessages == 1);
	CHECK(file.truncated.size() == 1);
	CHECK(file.undecoded.size() == 1);
	CHECK(file.missingEnds == 1);
	CHECK(file.strayBytes == 5);
	display(file);

	CHECK(decodeFile({}).messageCount == 0);
	display(decodeFile({}));
}

// Names must not send commands to the console
void testUnsafeName() {
	std::vector<int> values = makeSingleValues();
	values[188] = 0x1B;
	values[189] = '[';
	values[190] = 200;
	const SysExFile file = decodeFile(makeDump(0x02, 0x00, 1, values));
	CHECK(!file.singles.front().problems.empty());
	CHECK(holds(display(file), "\".[.AAAAA\""));
}

// A file cut at any place, then any bytes: never a failure
void testDamagedContent() {
	Bytes bytes = readFile(std::string(TEST_DATA_DIR) + "/xpander-multi-witness-m01.syx");
	append(bytes, makeDump(0x02, 0x00, 5, makeSingleValues()));
	append(bytes, makeDump(0x04, 0x01, 7, makeMatrix12Values()));
	for (std::size_t length = 0; length < bytes.size(); ++length) {
		const SysExFile file = decodeFile(Bytes(bytes.begin(), bytes.begin() + static_cast<std::ptrdiff_t>(length)));
		CHECK(file.singles.size() + file.multis.size() <= 3);
		display(file);
	}
	std::uint32_t random = 1;
	const auto next = [&random]() {
		random = random * 1664525u + 1013904223u;
		return random >> 16;
	};
	for (int round = 0; round < 300; ++round) {
		Bytes damaged = bytes;
		for (int i = 0; i < 20; ++i) {
			damaged[next() % damaged.size()] = static_cast<std::uint8_t>(next());
		}
		display(decodeFile(damaged));
	}
}

// The colours add escape sequences and change nothing else
void testColours() {
	const SysExFile file = decodeFile(readFile(std::string(TEST_DATA_DIR) + "/xpander-multi-witness-m01.syx"));
	std::ostringstream plain;
	std::ostringstream coloured;
	PatchPrinter(plain, file, false).printMulti(file.multis.at(0));
	PatchPrinter(coloured, file, true).printMulti(file.multis.at(0));
	std::string stripped;
	const std::string text = coloured.str();
	for (std::size_t i = 0; i < text.size(); ++i) {
		if (text[i] == '\x1b') {
			i = text.find('m', i);
		}
		else {
			stripped.push_back(text[i]);
		}
	}
	CHECK(text != plain.str());
	CHECK(stripped == plain.str());
}

void testAnalysis() {
	MultiPatch multi;
	multi.voices.resize(6);
	multi.zones = {{0, 0, 59, 0, {}}, {0, 60, 127, 0, {}}, {ZONE_INPUT_OMNI, 50, 70, 0, {}}};
	const std::vector<int> sources{0, 0, 1, 3, 9, 9};	// zone 1 twice, zone 2, CV 1, MIDI channel 1 twice
	for (std::size_t i = 0; i < sources.size(); ++i) {
		multi.voices[i].source = sources[i];
	}
	const std::vector<Part> parts = findParts(multi);
	CHECK(parts.size() == 4);
	CHECK(parts[0].voices == (std::vector<int>{1, 2}));
	CHECK(parts[3].voices == (std::vector<int>{5, 6}));
	CHECK(findSilentZones(multi) == std::vector<int>{3});
	const std::vector<Relation> relations = findRelations(parts);
	CHECK(relations.size() == 3);			// the CV input shares nothing
	CHECK(!relations[0].isLayer);			// zone 1 and zone 2
	CHECK(relations[1].isLayer);			// zone 1 and channel 1
	CHECK(relations[1].low == 0 && relations[1].high == 59);

	CHECK(describeNote(60) == "60 (C4)");
	CHECK(describeNote(0) == "0 (C-1)");
	CHECK(describeNumbers({0, 1, 2, 5, 7, 8}, "S") == "S00-S02 S05 S07 S08");
}

void testSingleUses() {
	Bytes bytes = readFile(std::string(TEST_DATA_DIR) + "/xpander-multi-witness-m01.syx");
	append(bytes, makeDump(0x02, 0x00, 22, makeSingleValues()));
	append(bytes, makeDump(0x02, 0x00, 50, makeSingleValues()));
	append(bytes, makeDump(0x02, 0x01, 3, std::vector<int>(XPANDER_MULTI_VALUE_COUNT, 127)));	// never programmed
	const SysExFile file = decodeFile(bytes);
	CHECK(file.multis.size() == 2);
	CHECK(!file.multis[1].isValid());
	const SingleUses uses = findSingleUses(file);
	CHECK(uses.multisBySingle.size() == 6);
	CHECK(uses.multisBySingle.at(22) == std::set<int>{1});
	CHECK(uses.missing == (std::set<int>{1, 23, 24, 25, 26}));
	CHECK(uses.unused == std::set<int>{50});
	display(file);
}

void testBackup(const std::string& fileName) {
	const SysExFile file = decodeFile(readFile(fileName));
	CHECK(file.messageCount == 200);
	CHECK(file.singles.size() == 100);
	CHECK(file.multis.size() == 100);
	CHECK(file.undecoded.empty());
	CHECK(file.truncated.empty());
	CHECK(file.strayBytes == 0);
	display(file);
}

}	// namespace

int main(int argc, char* argv[]) {
	testUnpack();
	testWitnesses();
	testSingle();
	testMatrix12();
	testOtherContent();
	testUnsafeName();
	testDamagedContent();
	testColours();
	testAnalysis();
	testSingleUses();
	if (argc > 1) {
		testBackup(argv[1]);
	}
	else {
		std::cout << "Backup: skipped, no file given\n";
	}
	std::cout << checkCount << " checks, " << failureCount << " failed\n";
	return failureCount == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
