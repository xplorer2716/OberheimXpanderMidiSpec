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
// Display of the patches: see PatchPrinter.h
//
// The tables use fprintf(). Reminder: %4d is a number on 4 columns, %-10s is a
// text on 10 columns, aligned on the left.
//
// Implements FTR-CON-001
//============================================================================

#include "PatchPrinter.h"
#include "PatchAnalysis.h"

// The program number of a message has 7 bits: 0 to 127, though the synthesizers
// only have 100 patches
static const int HIGHEST_PROGRAM = 127;

//============================================================================
// 1. VALUES TO TEXT
//============================================================================

// A name comes from the file and may hold any byte. Some bytes are commands for
// the console (colours, erase...): replace them by a dot.
// RQ-CON-006
static std::string readable(const std::string& name) {
	std::string text;
	for (char character : name) {
		if (character >= ' ' && character <= '~') {
			text += character;
		}
		else {
			text += '.';
		}
	}
	return text;
}

// Adds a word, after a space if the text has already some
// RQ-CON-009
static void addWord(std::string& text, const std::string& word) {
	if (!text.empty()) {
		text += " ";
	}
	text += word;
}

// A number, after a question mark if it is out of its limits
// RQ-CON-007
static std::string checkedNumber(int value, int lowest, int highest) {
	if (value < lowest || value > highest) {
		return "?" + std::to_string(value);
	}
	return std::to_string(value);
}

// The same with the sign: "+12", "-3", "0"
// RQ-CON-001, RQ-CON-007
static std::string checkedSigned(int value, int lowest, int highest) {
	const std::string text = checkedNumber(value, lowest, highest);
	if (value > 0 && value <= highest) {
		return "+" + text;
	}
	return text;
}

// "60 (C4)". The MIDI specification gives no octave number. Here the note 60,
// middle C, is C4. Other programs call it C3.
// RQ-CON-002
static std::string noteName(int note) {
	static const std::vector<std::string> names = {
		"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
	if (note < 0 || note > NOTE_MAX) {
		return std::to_string(note) + " (?)";
	}
	const int octave = note / 12 - 1;
	return std::to_string(note) + " (" + names[note % 12] + std::to_string(octave) + ")";
}

// RQ-CON-002
static std::string noteRange(int lowNote, int highNote) {
	if (lowNote == 0 && highNote == NOTE_MAX) {
		return "all notes";
	}
	return "notes " + noteName(lowNote) + " to " + noteName(highNote);
}

// RQ-CON-002
static std::string synthName(Synth synth) {
	if (synth == Synth::Matrix12) {
		return "Matrix-12";
	}
	return "Xpander";
}

// RQ-CON-002
static std::string sourceName(const VoiceSource& source) {
	const std::string number = std::to_string(source.number);
	if (source.kind == SourceKind::Zone) {
		return "Zone " + number;
	}
	if (source.kind == SourceKind::ControlVoltage) {
		return "CV " + number;
	}
	if (source.kind == SourceKind::MidiChannel) {
		return "MIDI ch " + number;
	}
	return "?" + number;
}

// RQ-CON-002
static std::string zoneInputName(int input) {
	if (input == ZONE_INPUT_OMNI) {
		return "OMNI";
	}
	if (input > ZONE_INPUT_OMNI) {
		return "?" + std::to_string(input);
	}
	return "MIDI ch " + std::to_string(input + 1);
}

// RQ-CON-002
static std::string panName(int pan, Synth synth) {
	if (pan == PAN_OUT_OF_MIX && synth == Synth::Xpander) {
		return "DIR (own output)";
	}
	if (pan == PAN_OUT_OF_MIX) {
		return "OFF (out of the mix)";
	}
	return nameOf(PAN_POSITIONS, pan);
}

// RQ-CON-001
static std::string followNames(int bits) {
	std::string text;
	if ((bits & FOLLOW_KEYBOARD) != 0) { addWord(text, "KEYBD"); }
	if ((bits & FOLLOW_LAG) != 0) { addWord(text, "LAG"); }
	if ((bits & FOLLOW_LEVER1) != 0) { addWord(text, "LEV1"); }
	if ((bits & FOLLOW_VIBRATO) != 0) { addWord(text, "VIB"); }
	if (text.empty()) { text = "-"; }
	return text;
}

// RQ-CON-001
static std::string vcoWaveNames(int bits) {
	std::string text;
	if ((bits & VCO_TRIANGLE) != 0) { addWord(text, "TRI"); }
	if ((bits & VCO_SAW) != 0) { addWord(text, "SAW"); }
	if ((bits & VCO_PULSE) != 0) { addWord(text, "PULSE"); }
	if ((bits & VCO_SYNC) != 0) { addWord(text, "SYNC"); }
	if ((bits & VCO_NOISE) != 0) { addWord(text, "NOISE"); }
	if (text.empty()) { text = "-"; }
	return text;
}

// RQ-CON-001
static std::string lagModeNames(int bits) {
	std::string text = "LINEAR";
	if ((bits & LAG_EXPO) != 0) { text = "EXPO"; }
	if ((bits & LAG_LEGATO) != 0) { addWord(text, "LEGATO"); }
	if ((bits & LAG_EQUAL_TIME) != 0) { addWord(text, "EQUAL TIME"); }
	return text;
}

// RQ-CON-001
static std::string envelopeModeNames(const Envelope& envelope) {
	std::string text = "SINGLE";
	if ((envelope.flags & ENVELOPE_MULTI) != 0) { text = "MULTI"; }
	if ((envelope.flags & ENVELOPE_RESET) != 0) { addWord(text, "RESET"); }
	if ((envelope.flags & ENVELOPE_FREERUN) != 0) { addWord(text, "FREERUN"); }
	if ((envelope.flags & ENVELOPE_DADR) != 0) { addWord(text, "DADR"); }
	if ((envelope.flags & ENVELOPE_EXTRIG) != 0) { addWord(text, "EXTRIG"); }
	if ((envelope.flags & ENVELOPE_LFOTRIG) != 0) {
		addWord(text, "LFOTRIG=" + nameOf(TRIGGER_LFOS, envelope.triggerLfo));
	}
	if ((envelope.flags & ENVELOPE_GATED) != 0) { addWord(text, "GATED"); }
	return text;
}

// RQ-CON-001
static std::string rampModeNames(const Ramp& ramp) {
	std::string text = "SINGLE";
	if ((ramp.flags & RAMP_MULTI) != 0) { text = "MULTI"; }
	if ((ramp.flags & RAMP_EXTRIG) != 0) { addWord(text, "EXTRIG"); }
	if ((ramp.flags & RAMP_LFOTRIG) != 0) {
		addWord(text, "LFOTRIG=" + nameOf(TRIGGER_LFOS, ramp.triggerLfo));
	}
	if ((ramp.flags & RAMP_GATED) != 0) { addWord(text, "GATED"); }
	return text;
}

// "1 2 3"
// RQ-CON-002
static std::string voiceNumbers(const std::vector<int>& voices) {
	std::string text;
	for (int voice : voices) {
		addWord(text, std::to_string(voice));
	}
	return text;
}

// "S07": a letter (S or M) and the program number on two digits
// RQ-CON-003
static std::string programName(const std::string& letter, int program) {
	std::string number = std::to_string(program);
	if (program < 10) {
		number = "0" + number;
	}
	return letter + number;
}

// Program numbers in order, the runs being shortened: "S00-S02 S05 S07-S99"
// RQ-CON-003, RQ-CON-004
static std::string programNames(const std::string& letter, const std::vector<int>& programs) {
	// One box for each number. The extra one, always false, ends the last run.
	std::vector<bool> isPresent(HIGHEST_PROGRAM + 2, false);
	for (int program : programs) {
		isPresent[program] = true;
	}
	std::string text;
	int first = 0;
	while (first <= HIGHEST_PROGRAM) {
		if (!isPresent[first]) {
			first++;
			continue;
		}
		int last = first;
		while (isPresent[last + 1]) {
			last++;
		}
		if (last == first) {
			addWord(text, programName(letter, first));
		}
		else {
			addWord(text, programName(letter, first) + "-" + programName(letter, last));
		}
		first = last + 1;
	}
	return text;
}

// "VCF mode 31, LFO1 wave 7"
// RQ-CON-007
static std::string problemList(const std::vector<std::string>& problems) {
	std::string text;
	for (const std::string& problem : problems) {
		if (!text.empty()) {
			text += ", ";
		}
		text += problem;
	}
	return text;
}

//============================================================================
// 2. LINES
//============================================================================

// Colours are sent to the console as an "escape sequence": ESC [ number m.
// 0 comes back to the normal colour.
// RQ-CON-008, DEC-CON-002
static void printColoured(const Output& output, const char* colour, const std::string& text) {
	if (output.useColours) {
		std::fprintf(output.file, "\x1b[%sm%s\x1b[0m", colour, text.c_str());
	}
	else {
		std::fprintf(output.file, "%s", text.c_str());
	}
}

// "== TITLE ======================="
// RQ-CON-008, RQ-CON-009
static void printTitle(const Output& output, const std::string& title) {
	std::string line = "== " + title + " ";
	while (line.size() < DISPLAY_WIDTH) {
		line += "=";
	}
	std::fprintf(output.file, "\n");
	printColoured(output, "36", line);	// 36: cyan
	std::fprintf(output.file, "\n");
}

// Text after a label, cut between two words where the line is full. The next
// lines start with "nextLabel", as long as the first label.
// RQ-CON-009
static void printWrapped(const Output& output, const char* colour, const std::string& label,
						 const std::string& nextLabel, const std::string& text) {
	std::string line;
	std::string word;
	std::string currentLabel = label;
	for (char character : text + " ") {		// the last space ends the last word
		if (character != ' ') {
			word += character;
			continue;
		}
		if (!line.empty() && label.size() + line.size() + 1 + word.size() > DISPLAY_WIDTH) {
			printColoured(output, colour, currentLabel);
			std::fprintf(output.file, "%s\n", line.c_str());
			currentLabel = nextLabel;
			line = "";
		}
		if (!word.empty()) {
			addWord(line, word);
		}
		word = "";
	}
	printColoured(output, colour, currentLabel);
	std::fprintf(output.file, "%s\n", line.c_str());
}

// RQ-CON-008, RQ-CON-009
static void printField(const Output& output, const std::string& name, const std::string& text) {
	std::string label = "  " + name;
	while (label.size() < 18) {
		label += " ";
	}
	printWrapped(output, "36", label, std::string(18, ' '), text);
}

// RQ-CON-007, RQ-CON-008
static void printWarning(const Output& output, const std::string& text) {
	printWrapped(output, "33", "  ! ", "  ! ", text);	// 33: yellow
}

//============================================================================
// 3. ONE SINGLE PATCH
//============================================================================

// RQ-CON-001
static void printModulations(const Output& output, const SinglePatch& patch) {
	int usedCount = 0;
	for (const Modulation& modulation : patch.modulations) {
		if (modulation.isUsed) {
			usedCount++;
		}
	}
	std::fprintf(output.file, "  MODULATIONS: %d of %d (source > destination, amount)\n", usedCount, MODULATION_COUNT);

	// Three on each line
	int column = 0;
	for (const Modulation& modulation : patch.modulations) {
		if (!modulation.isUsed) {
			continue;
		}
		std::fprintf(output.file, "   %-4s > %-9s%4s%-9s",
			nameOf(MODULATION_SOURCES, modulation.source).c_str(),
			nameOf(MODULATION_DESTINATIONS, modulation.destination).c_str(),
			checkedSigned(modulation.amount, -63, 63).c_str(),
			modulation.isQuantized ? " QUANT" : "");
		column++;
		if (column == 3) {
			std::fprintf(output.file, "\n");
			column = 0;
		}
	}
	if (column > 0) {
		std::fprintf(output.file, "\n");
	}
}

// RQ-CON-001, DEC-CON-001
void printSingle(const Output& output, const SinglePatch& patch) {
	std::FILE* file = output.file;
	printTitle(output, "SINGLE " + programName("", patch.program) + " \"" + readable(patch.name)
		+ "\" (Xpander or Matrix-12)");
	if (!patch.problems.empty()) {
		printWarning(output, "Codes that mean nothing, shown with \"?\": " + problemList(patch.problems));
	}

	std::fprintf(file, "  VCO      FREQ  DETUNE    PW   VOL   WAVES                     FREQ FOLLOWS\n");
	for (int i = 0; i < VCO_COUNT; i++) {
		const Vco& vco = patch.vcos[i];
		std::fprintf(file, "   %d%11d%8s%6d%6d   %-26s%s\n", i + 1, vco.frequency,
			checkedSigned(vco.detune, DETUNE_MIN, DETUNE_MAX).c_str(), vco.pulseWidth, vco.volume,
			vcoWaveNames(vco.waves).c_str(), followNames(vco.follows).c_str());
	}

	const Vcf& vcf = patch.vcf;
	std::fprintf(file, "  VCF      FREQ     RES  VCA1  VCA2   MODE                      FREQ FOLLOWS\n");
	std::fprintf(file, "%15d%8d%6d%6d   %-26s%s\n", vcf.frequency, vcf.resonance, vcf.vca1, vcf.vca2,
		nameOf(FILTER_MODES, vcf.mode).c_str(), followNames(vcf.follows).c_str());

	const FmLag& fmLag = patch.fmLag;
	std::fprintf(file, "  FM              amplitude %d, to %s\n", fmLag.fmAmplitude,
		nameOf(FM_DESTINATIONS, fmLag.fmDestination).c_str());
	std::fprintf(file, "  LAG             input %s, rate %d, %s\n", nameOf(MODULATION_SOURCES, fmLag.lagInput).c_str(),
		fmLag.lagRate, lagModeNames(fmLag.lagMode).c_str());

	std::fprintf(file, "  LFO     SPEED     AMP   WAVE              LAG   RETRIGGER\n");
	for (int i = 0; i < LFO_COUNT; i++) {
		const Lfo& lfo = patch.lfos[i];
		std::string wave = nameOf(LFO_WAVES, lfo.wave);
		if (lfo.wave == LFO_WAVE_SAMPLE) {
			wave += " of " + nameOf(MODULATION_SOURCES, lfo.sampledSource);
		}
		std::string retrigger = nameOf(LFO_RETRIGGER_MODES, lfo.retriggerMode);
		if (lfo.retriggerMode != 0) {
			retrigger += " at point " + std::to_string(lfo.retriggerPoint);
		}
		std::fprintf(file, "   %d%11d%8d   %-18s%-6s%s\n", i + 1, lfo.speed, lfo.amplitude, wave.c_str(),
			(lfo.lag & 1) != 0 ? "ON" : "off", retrigger.c_str());
	}

	std::fprintf(file, "  ENV  DELAY ATTACK  DECAY SUSTAIN RELEASE   AMP   MODE\n");
	for (int i = 0; i < ENVELOPE_COUNT; i++) {
		const Envelope& envelope = patch.envelopes[i];
		std::fprintf(file, "   %d%7d%7d%7d%8d%8d%6d   %s\n", i + 1, envelope.delay, envelope.attack,
			envelope.decay, envelope.sustain, envelope.release, envelope.amplitude,
			envelopeModeNames(envelope).c_str());
	}

	std::fprintf(file, "  TRACK   INPUT   POINTS 1 TO 5\n");
	for (int i = 0; i < TRACK_COUNT; i++) {
		const Track& track = patch.tracks[i];
		std::fprintf(file, "   %d%11s  ", i + 1, nameOf(MODULATION_SOURCES, track.input).c_str());
		for (int point : track.points) {
			std::fprintf(file, "%4d", point);
		}
		std::fprintf(file, "\n");
	}

	std::fprintf(file, "  RAMP     RATE   MODE\n");
	for (int i = 0; i < RAMP_COUNT; i++) {
		const Ramp& ramp = patch.ramps[i];
		std::fprintf(file, "   %d%11d   %s\n", i + 1, ramp.rate, rampModeNames(ramp).c_str());
	}

	printModulations(output, patch);
}

//============================================================================
// 4. ONE MULTI PATCH
//============================================================================

// "22 "STRINGS"", with the name if the file holds this single patch
// RQ-CON-002
static std::string singleOfVoice(const MultiVoice& voice, const SysExFile& file) {
	if (voice.singlePatch > PROGRAM_MAX) {
		return "?" + std::to_string(voice.singlePatch);
	}
	const SinglePatch* single = findSingle(file, voice.singlePatch);
	if (single == nullptr) {
		return programName("", voice.singlePatch) + " (not in this file)";
	}
	return programName("", voice.singlePatch) + " \"" + readable(single->name) + "\"";
}

// RQ-CON-002
static void printVoices(const Output& output, const MultiPatch& multi, const SysExFile& file) {
	const bool isMatrix12 = multi.synth == Synth::Matrix12;
	std::fprintf(output.file, "  VOICE  SINGLE PATCH          PLAYED BY    TRANSPOSE  %sVOLUME  PAN\n",
		isMatrix12 ? "DETUNE  " : "");
	int number = 1;
	for (const MultiVoice& voice : multi.voices) {
		std::fprintf(output.file, "%5d    %-22s%-13s%9s", number, singleOfVoice(voice, file).c_str(),
			sourceName(voice.source).c_str(), checkedSigned(voice.transpose, TRANSPOSE_MIN, TRANSPOSE_MAX).c_str());
		if (isMatrix12) {
			std::fprintf(output.file, "%8s", checkedSigned(voice.detune, DETUNE_MIN, DETUNE_MAX).c_str());
		}
		std::fprintf(output.file, "%8s  %s\n", checkedNumber(voice.volume, 0, LEVEL_MAX).c_str(),
			panName(voice.pan, multi.synth).c_str());
		number++;
	}
}

// The numbers of the voices played by a zone. Empty if the zone plays nothing.
// RQ-CON-002
static std::vector<int> voicesOfZone(const MultiPatch& multi, int zoneNumber) {
	std::vector<int> voices;
	int voiceNumber = 1;
	for (const MultiVoice& voice : multi.voices) {
		if (voice.source.kind == SourceKind::Zone && voice.source.number == zoneNumber) {
			voices.push_back(voiceNumber);
		}
		voiceNumber++;
	}
	return voices;
}

// RQ-CON-002
static void printZones(const Output& output, const MultiPatch& multi) {
	const bool isMatrix12 = multi.synth == Synth::Matrix12;
	std::fprintf(output.file, "  ZONE   INPUT        LOW NOTE    HIGH NOTE   MODE       %sVOICES\n",
		isMatrix12 ? "OPTIONS  " : "");
	int number = 1;
	for (const MultiZone& zone : multi.zones) {
		std::fprintf(output.file, "%5d    %-13s%-12s%-12s%-11s", number, zoneInputName(zone.input).c_str(),
			noteName(zone.lowNote).c_str(), noteName(zone.highNote).c_str(), nameOf(ZONE_MODES, zone.mode).c_str());
		if (isMatrix12) {
			std::fprintf(output.file, "raw %-5d", zone.options);	// the meaning of its bits is not known
		}
		std::string voices = voiceNumbers(voicesOfZone(multi, number));
		if (voices.empty()) {
			voices = "none";
		}
		std::fprintf(output.file, "%s\n", voices.c_str());
		number++;
	}
}

// " (moved by LEV2, amount 20)", or nothing if the source is OFF
// RQ-CON-002
static std::string vibratoModulation(int source, int amount) {
	if (source == 0) {
		return "";
	}
	return " (moved by " + nameOf(VIBRATO_SOURCES, source) + ", amount " + checkedNumber(amount, 0, LEVEL_MAX) + ")";
}

// RQ-CON-002
static void printVibrato(const Output& output, const Vibrato& vibrato) {
	std::string lag = checkedNumber(vibrato.lag, 0, 1);
	if (vibrato.lag == 0) { lag = "off"; }
	if (vibrato.lag == 1) { lag = "on"; }
	printField(output, "VIBRATO", nameOf(VIBRATO_WAVES, vibrato.wave)
		+ ", speed " + checkedNumber(vibrato.speed, 0, LEVEL_MAX)
		+ vibratoModulation(vibrato.speedSource, vibrato.speedAmount)
		+ ", amplitude " + checkedNumber(vibrato.amplitude, 0, LEVEL_MAX)
		+ vibratoModulation(vibrato.amplitudeSource, vibrato.amplitudeAmount)
		+ ", lag " + lag);
}

// The multi patch in words: who plays what, then the layers and the splits
// RQ-CON-002
static void printInShort(const Output& output, const MultiPatch& multi) {
	std::fprintf(output.file, "  IN SHORT\n");
	const std::vector<Part> parts = findParts(multi);
	for (const Part& part : parts) {
		std::string text = "voice ";
		if (part.voices.size() > 1) {
			text = "voices ";
		}
		text += voiceNumbers(part.voices);
		if (part.channel == NO_CHANNEL) {
			text += ", played by the CV input";
		}
		else if (part.channel == ALL_CHANNELS) {
			text += ", any MIDI channel, " + noteRange(part.lowNote, part.highNote);
		}
		else {
			text += ", MIDI channel " + std::to_string(part.channel) + ", " + noteRange(part.lowNote, part.highNote);
		}
		if (part.source.kind == SourceKind::Zone) {
			text += ", " + nameOf(ZONE_MODES, multi.zones[part.source.number - 1].mode);
		}
		printField(output, "  " + sourceName(part.source), text);
	}

	for (const Relation& relation : findRelations(parts)) {
		const std::string names = sourceName(parts[relation.firstPart].source) + " + "
			+ sourceName(parts[relation.secondPart].source);
		if (relation.isLayer) {
			printField(output, "  Layer", names + ": play together on " + noteRange(relation.lowNote, relation.highNote));
		}
		else {
			printField(output, "  Split", names + ": each its own notes");
		}
	}
}

// RQ-CON-002, DEC-CON-001, DEC-SYX-004
void printMulti(const Output& output, const MultiPatch& multi, const SysExFile& file) {
	printTitle(output, "MULTI " + programName("", multi.program) + " \"" + readable(multi.name) + "\" for "
		+ synthName(multi.synth));
	if (multi.synth == Synth::Matrix12) {
		printWarning(output, "UNVERIFIED LAYOUT. It fits one file of unknown origin, but was never checked on an "
			"instrument: some settings may be wrong. The order of the bits of the zone options is not known.");
	}
	const bool isValid = multi.problems.empty();
	if (!isValid) {
		std::string cause = "probably never programmed";
		if (multi.synth == Synth::Matrix12) {
			cause = "never programmed, or the layout is not this one";
		}
		printWarning(output, "NOT VALID, " + cause + ". Values that no setting gives: "
			+ problemList(multi.problems));
	}
	printVoices(output, multi, file);
	printZones(output, multi);
	printVibrato(output, multi.vibrato);
	if (isValid) {	// else the values are not worth a comment
		printInShort(output, multi);
	}
}

//============================================================================
// 5. LIST
//============================================================================

// RQ-CON-003
static void printSingleList(const Output& output, const SysExFile& file) {
	printTitle(output, "SINGLE PATCHES (" + std::to_string(file.singles.size()) + ")");
	// A file may hold its patches in any order: show them by number, 7 on a line
	int column = 0;
	for (int program = 0; program <= HIGHEST_PROGRAM; program++) {
		for (const SinglePatch& single : file.singles) {
			if (single.program != program) {
				continue;
			}
			std::fprintf(output.file, "  %s %-9s", programName("", program).c_str(), readable(single.name).c_str());
			column++;
			if (column == 7) {
				std::fprintf(output.file, "\n");
				column = 0;
			}
		}
	}
	if (column > 0) {
		std::fprintf(output.file, "\n");
	}
}

// One line: number, name, synthesizer, single patch of each voice
// RQ-CON-003
static void printMultiLine(const Output& output, const MultiPatch& multi) {
	std::string singles;
	for (const MultiVoice& voice : multi.voices) {
		addWord(singles, programName("", voice.singlePatch));
	}
	std::fprintf(output.file, "  %s %-10s%-11s%s\n", programName("", multi.program).c_str(),
		readable(multi.name).c_str(), synthName(multi.synth).c_str(), singles.c_str());
}

// RQ-CON-003
static void printMultiList(const Output& output, const SysExFile& file) {
	printTitle(output, "MULTI PATCHES (" + std::to_string(file.multis.size()) + ")");
	std::vector<int> notValid;
	std::fprintf(output.file, "  NO NAME      SYNTH      SINGLES OF THE VOICES\n");
	for (int program = 0; program <= HIGHEST_PROGRAM; program++) {
		for (const MultiPatch& multi : file.multis) {
			if (multi.program != program) {
				continue;
			}
			if (multi.problems.empty()) {
				printMultiLine(output, multi);
			}
			else {
				notValid.push_back(program);
			}
		}
	}
	if (!notValid.empty()) {
		printWarning(output, "Not valid (" + std::to_string(notValid.size()) + "), probably never programmed: "
			+ programNames("M", notValid));
	}
}

// RQ-CON-003, DEC-CON-001
void printList(const Output& output, const SysExFile& file) {
	if (!file.singles.empty()) {
		printSingleList(output, file);
	}
	if (!file.multis.empty()) {
		printMultiList(output, file);
	}
}

//============================================================================
// 6. DUMPS THAT WERE NOT DECODED
//============================================================================

// The values, 10 on a line, then the same as text: a name would be visible
// RQ-CON-005, DEC-CON-001
void printUndecoded(const Output& output, const SysExFile& file) {
	for (const UndecodedDump& dump : file.undecoded) {
		printTitle(output, "NOT DECODED");
		printWarning(output, dump.description
			+ ". The layout is not the known one: here are the values, without meaning.");
		std::fprintf(output.file, "  VALUES      +0  +1  +2  +3  +4  +5  +6  +7  +8  +9   AS TEXT\n");
		const int count = static_cast<int>(dump.values.size());
		for (int start = 0; start < count; start += 10) {
			std::string numbers;
			std::string text;
			for (int i = start; i < start + 10 && i < count; i++) {
				char number[8];
				std::snprintf(number, sizeof(number), "%4d", dump.values[i]);
				numbers += number;
				text += static_cast<char>(dump.values[i]);
			}
			std::fprintf(output.file, "%8d  %-40s   %s\n", start, numbers.c_str(), readable(text).c_str());
		}
	}
}

//============================================================================
// 7. SYNTHESIS
//============================================================================

// A single patch dump is the same for both synthesizers. Only the multi patches
// tell where the file comes from.
// RQ-CON-004
static void printSynth(const Output& output, int xpanderCount, int matrix12Count) {
	std::string text = "Xpander or Matrix-12: a single patch dump does not tell which";
	if (xpanderCount > 0 && matrix12Count > 0) {
		text = "both: the multi patches come from an Xpander and from a Matrix-12";
	}
	else if (xpanderCount > 0) {
		text = "Xpander, told by the multi patches";
	}
	else if (matrix12Count > 0) {
		text = "Matrix-12, told by the multi patches";
	}
	printField(output, "Synthesizer", text);
}

// RQ-CON-004
static void printMultiCounts(const Output& output, const SysExFile& file) {
	int xpanderCount = 0;
	int matrix12Count = 0;
	std::vector<int> valid;
	std::vector<int> notValid;
	for (const MultiPatch& multi : file.multis) {
		if (multi.synth == Synth::Xpander) {
			xpanderCount++;
		}
		else {
			matrix12Count++;
		}
		if (multi.problems.empty()) {
			valid.push_back(multi.program);
		}
		else {
			notValid.push_back(multi.program);
		}
	}
	if (!file.multis.empty() || !file.singles.empty()) {
		printSynth(output, xpanderCount, matrix12Count);
	}
	if (file.multis.empty()) {
		return;
	}

	std::string text = std::to_string(file.multis.size()) + ": " + std::to_string(xpanderCount) + " for Xpander, "
		+ std::to_string(matrix12Count) + " for Matrix-12";
	if (matrix12Count > 0) {
		text += " (unverified layout)";
	}
	printField(output, "Multi patches", text);
	if (!valid.empty()) {
		printField(output, "", "valid: " + programNames("M", valid));
	}
	if (!notValid.empty()) {
		printField(output, "", "not valid, probably never programmed: " + programNames("M", notValid));
	}
}

// RQ-CON-004
static void printSingleCounts(const Output& output, const SysExFile& file) {
	if (file.singles.empty()) {
		return;
	}
	std::vector<int> all;
	std::vector<int> withProblems;
	for (const SinglePatch& single : file.singles) {
		all.push_back(single.program);
		if (!single.problems.empty()) {
			withProblems.push_back(single.program);
		}
	}
	printField(output, "Single patches", std::to_string(all.size()) + ": " + programNames("S", all));
	if (!withProblems.empty()) {
		printField(output, "", std::to_string(withProblems.size()) + " with codes that mean nothing: "
			+ programNames("S", withProblems));
	}
}

// Which single patches the multi patches use
// RQ-CON-004
static void printSingleUses(const Output& output, const SysExFile& file) {
	if (file.multis.empty()) {
		return;
	}
	std::vector<int> missing;	// used, but not in the file
	std::vector<int> unused;	// in the file, but not used
	bool isAnyUsed = false;
	std::string label = "Singles used";
	for (int program = 0; program <= PROGRAM_MAX; program++) {
		const SinglePatch* single = findSingle(file, program);
		const std::vector<int> multis = findMultisUsing(file, program);
		if (!multis.empty()) {
			isAnyUsed = true;
		}
		if (single == nullptr && !multis.empty()) {
			missing.push_back(program);
		}
		if (single != nullptr && multis.empty()) {
			unused.push_back(program);
		}
		if (single != nullptr && !multis.empty()) {
			printField(output, label, programName("S", program) + " \"" + readable(single->name) + "\" by "
				+ programNames("M", multis));
			label = "";		// only on the first line
		}
	}
	if (!isAnyUsed) {
		printField(output, label, "not known: no multi patch of this file tells it");
		return;
	}
	if (!missing.empty()) {
		printField(output, "Singles missing", std::to_string(missing.size()) + " used but not in this file: "
			+ programNames("S", missing));
	}
	if (!unused.empty()) {
		printField(output, "Singles unused", std::to_string(unused.size()) + " used by no valid multi patch: "
			+ programNames("S", unused));
	}
}

// What is not a patch, and what is damaged
// RQ-CON-004
static void printOtherMessages(const Output& output, const SysExFile& file) {
	printField(output, "Skipped", "other Oberheim messages: " + std::to_string(file.otherOberheimCount)
		+ ", other makers: " + std::to_string(file.otherMakerCount)
		+ ", bytes outside of any message: " + std::to_string(file.strayByteCount));
	if (file.missingEndCount > 0) {
		printWarning(output, "Decoded although their last byte F7 is missing: " + std::to_string(file.missingEndCount));
	}
	for (const std::string& text : file.truncated) {
		printWarning(output, "Truncated: " + text);
	}
	for (const UndecodedDump& dump : file.undecoded) {
		printWarning(output, "Not decoded, wrong size: " + dump.description);
	}
}

// RQ-CON-004, DEC-CON-001
void printSynthesis(const Output& output, const SysExFile& file) {
	printTitle(output, "SYNTHESIS");
	printField(output, "File", std::to_string(file.byteCount) + " bytes, system exclusive messages: "
		+ std::to_string(file.messageCount));
	printMultiCounts(output, file);
	printSingleCounts(output, file);
	printSingleUses(output, file);
	printOtherMessages(output, file);
}
