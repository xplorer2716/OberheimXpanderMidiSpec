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

#include "PatchPrinter.h"

#include <algorithm>
#include <ostream>
#include <sstream>

namespace xpander {

namespace {

//----------------------------------------------------------------------------
// Text
//----------------------------------------------------------------------------

std::string left(const std::string& text, std::size_t width) {
	return text.size() < width ? text + std::string(width - text.size(), ' ') : text;
}

std::string right(const std::string& text, std::size_t width) {
	return text.size() < width ? std::string(width - text.size(), ' ') + text : text;
}

std::string right(int value, std::size_t width) {
	return right(std::to_string(value), width);
}

std::string cut(const std::string& text, std::size_t width) {
	return text.size() <= width ? text : text.substr(0, width - 3) + "...";
}

std::string trimEnd(const std::string& text) {
	return text.substr(0, text.find_last_not_of(' ') + 1);
}

std::string twoDigits(int number) {
	return (number < 10 ? "0" : "") + std::to_string(number);
}

// "1 message", "2 messages"
std::string counted(std::size_t count, const std::string& what) {
	return std::to_string(count) + " " + what + (count == 1 ? "" : "s");
}

std::string withSign(int value) {
	return (value > 0 ? "+" : "") + std::to_string(value);
}

// A name comes from a file: characters that could disturb a console become dots
std::string readable(const std::string& name) {
	std::string text = name;
	std::replace_if(text.begin(), text.end(), [](char character) {
		const auto code = static_cast<unsigned char>(character);
		return code < 0x20 || code > 0x7E;
	}, '.');
	return text;
}

//----------------------------------------------------------------------------
// Values
//----------------------------------------------------------------------------

// A value that means nothing is shown as it is, after a question mark
template <std::size_t N>
std::string nameOf(const std::array<const char*, N>& names, int value) {
	const bool isKnown = value >= 0 && value < static_cast<int>(N);
	return isKnown ? names[static_cast<std::size_t>(value)] : "?" + std::to_string(value);
}

template <std::size_t N>
std::string namesOf(const std::array<Flag, N>& flags, int value) {
	std::string text;
	for (const Flag& flag : flags) {
		if ((value & flag.mask) != 0) {
			text += (text.empty() ? "" : " ") + std::string(flag.name);
		}
	}
	return text.empty() ? "-" : text;
}

std::string checked(int value, Range range) {
	return range.contains(value) ? std::to_string(value) : "?" + std::to_string(value);
}

std::string describe(const VoiceSource& source) {
	switch (source.kind) {
	case VoiceSource::Kind::Zone: return "Zone " + std::to_string(source.number);
	case VoiceSource::Kind::ControlVoltage: return "CV " + std::to_string(source.number);
	case VoiceSource::Kind::MidiChannel: return "MIDI ch " + std::to_string(source.number);
	case VoiceSource::Kind::Invalid: break;
	}
	return "?" + std::to_string(source.number);
}

std::string describeZoneInput(int input) {
	if (!ZONE_INPUT_RANGE.contains(input)) {
		return "?" + std::to_string(input);
	}
	return input == ZONE_INPUT_OMNI ? "OMNI" : "MIDI ch " + std::to_string(input + 1);
}

std::string describeNotes(int low, int high) {
	if (low == NOTE_RANGE.low && high == NOTE_RANGE.high) {
		return "all notes";
	}
	return "notes " + describeNote(low) + " to " + describeNote(high);
}

// The place of the voice between left and right, then its name
std::string describePan(const MultiPatch& multi, int pan) {
	constexpr std::size_t POSITION_COUNT = 7;
	std::string bar(POSITION_COUNT, '-');
	if (pan == PAN_OUT_OF_MIX) {
		return "[" + std::string(POSITION_COUNT, ' ') + "] "
			+ (multi.synth == Synth::Xpander ? "DIR, own output" : "OFF, out of the mix");
	}
	if (pan >= 0 && pan < PAN_OUT_OF_MIX) {
		bar[static_cast<std::size_t>(pan)] = 'O';
	}
	return "[" + bar + "] " + nameOf(PAN_POSITIONS, pan);
}

std::string describeVoices(const std::vector<int>& voices) {
	std::string text = voices.size() == 1 ? "voice" : "voices";
	for (const int voice : voices) {
		text += " " + std::to_string(voice);
	}
	return text;
}

// "Z1:123 CV2:4": the voices played by each source
std::string describeShort(const MultiPatch& multi) {
	std::string text;
	for (const Part& part : findParts(multi)) {
		const char* kind = part.source.kind == VoiceSource::Kind::Zone ? "Z"
			: part.source.kind == VoiceSource::Kind::ControlVoltage ? "CV" : "CH";
		text += (text.empty() ? "" : "  ") + std::string(kind) + std::to_string(part.source.number) + ":";
		for (std::size_t i = 0; i < part.voices.size(); ++i) {
			text += (i == 0 ? "" : ",") + std::to_string(part.voices[i]);
		}
	}
	return text;
}

const char* nameOf(Synth synth) {
	return synth == Synth::Xpander ? "Xpander" : "Matrix-12";
}

std::string describeEnvelopeFlags(const Envelope& envelope) {
	const int flags = envelope.flags;
	std::string text = (flags & ENVELOPE_MULTI) != 0 ? "MULTI" : "SINGLE";
	if ((flags & ENVELOPE_RESET) != 0) { text += " RESET"; }
	if ((flags & ENVELOPE_FREERUN) != 0) { text += " FREERUN"; }
	if ((flags & ENVELOPE_DADR) != 0) { text += " DADR"; }
	if ((flags & ENVELOPE_EXTRIG) != 0) { text += " EXTRIG"; }
	if ((flags & ENVELOPE_LFOTRIG) != 0) { text += " LFOTRIG=" + nameOf(LFO_TRIGGER_SOURCES, envelope.triggerLfo); }
	if ((flags & ENVELOPE_GATED) != 0) { text += " GATED"; }
	return text;
}

std::string describeRampFlags(const Ramp& ramp) {
	std::string text = (ramp.flags & RAMP_MULTI) != 0 ? "MULTI" : "SINGLE";
	if ((ramp.flags & RAMP_EXTRIG) != 0) { text += " EXTRIG"; }
	if ((ramp.flags & RAMP_LFOTRIG) != 0) { text += " LFOTRIG=" + nameOf(LFO_TRIGGER_SOURCES, ramp.triggerLfo); }
	if ((ramp.flags & RAMP_GATED) != 0) { text += " GATED"; }
	return text;
}

std::string describeLagMode(int mode) {
	std::string text = (mode & LAG_EXPO) != 0 ? "EXPO" : "LINEAR";
	if ((mode & LAG_LEGATO) != 0) { text += " LEGATO"; }
	if ((mode & LAG_EQUAL_TIME) != 0) { text += " EQUAL TIME"; }
	return text;
}

std::string joinFirst(const std::vector<std::string>& texts, std::size_t maxCount) {
	std::string text;
	for (std::size_t i = 0; i < texts.size() && i < maxCount; ++i) {
		text += (i == 0 ? "" : ", ") + texts[i];
	}
	if (texts.size() > maxCount) {
		text += ", and " + std::to_string(texts.size() - maxCount) + " more";
	}
	return text;
}

// The numbers found several times
template <typename Patch>
std::set<int> findDuplicates(const std::vector<Patch>& patches) {
	std::set<int> seen;
	std::set<int> duplicates;
	for (const Patch& patch : patches) {
		if (!seen.insert(patch.program).second) {
			duplicates.insert(patch.program);
		}
	}
	return duplicates;
}

// A backup may hold its patches from the last to the first
template <typename Patch>
std::vector<const Patch*> sortByProgram(const std::vector<Patch>& patches) {
	std::vector<const Patch*> sorted;
	for (const Patch& patch : patches) {
		sorted.push_back(&patch);
	}
	std::stable_sort(sorted.begin(), sorted.end(),
		[](const Patch* a, const Patch* b) { return a->program < b->program; });
	return sorted;
}

template <typename Patch>
std::set<int> findPrograms(const std::vector<Patch>& patches) {
	std::set<int> programs;
	for (const Patch& patch : patches) {
		programs.insert(patch.program);
	}
	return programs;
}

const char* const UNVERIFIED_LAYOUT =
	"UNVERIFIED LAYOUT. No real Matrix-12 multi patch dump was available: this decoding follows "
	"the untested structure of the original specification and may be wrong. That structure has no place for the "
	"single patch of each voice, and the order of the bits of the zone options is not known.";

}	// namespace

//----------------------------------------------------------------------------
// Layout
//----------------------------------------------------------------------------

PatchPrinter::PatchPrinter(std::ostream& out, const SysExFile& file, bool useColours)
	: _out(out), _file(file), _useColours(useColours) {}

std::string PatchPrinter::styled(Style style, const std::string& text) const {
	if (!_useColours) {
		return text;
	}
	const char* code = "";
	switch (style) {
	case Style::Title: code = "\x1b[1;36m"; break;		// bold cyan
	case Style::Header: code = "\x1b[36m"; break;		// cyan
	case Style::Warning: code = "\x1b[33m"; break;		// yellow
	case Style::Dim: code = "\x1b[90m"; break;			// grey
	}
	return code + text + "\x1b[0m";
}

void PatchPrinter::printTitle(const std::string& text) {
	const std::string start = "== " + text + " ";
	const std::size_t rest = start.size() < WIDTH ? WIDTH - start.size() : 0;
	_out << "\n" << styled(Style::Title, start + std::string(rest, '=')) << "\n";
}

void PatchPrinter::printHeader(const std::string& text) {
	_out << styled(Style::Header, text) << "\n";
}

void PatchPrinter::printField(const std::string& label, const std::string& text) {
	constexpr std::size_t LABEL_WIDTH = 18;
	std::istringstream words(text);
	std::string word;
	std::string line;
	std::string start = "  " + left(label, LABEL_WIDTH - 2);
	while (words >> word) {
		if (!line.empty() && LABEL_WIDTH + line.size() + 1 + word.size() > WIDTH) {
			_out << styled(Style::Header, start) << line << "\n";
			start = std::string(LABEL_WIDTH, ' ');
			line.clear();
		}
		line += (line.empty() ? "" : " ") + word;
	}
	_out << styled(Style::Header, start) << line << "\n";
}

void PatchPrinter::printWarning(const std::string& text) {
	std::istringstream words(text);
	std::string word;
	std::string line = "  !";
	while (words >> word) {
		if (line.size() + 1 + word.size() > WIDTH) {
			_out << styled(Style::Warning, line) << "\n";
			line = "  !";
		}
		line += " " + word;
	}
	_out << styled(Style::Warning, line) << "\n";
}

//----------------------------------------------------------------------------
// List
//----------------------------------------------------------------------------

void PatchPrinter::printList() {
	if (!_file.singles.empty()) {
		printSingleList();
	}
	if (!_file.multis.empty()) {
		printMultiList();
	}
}

void PatchPrinter::printSingleList() {
	constexpr std::size_t COLUMN_COUNT = 7;
	printTitle("SINGLE PATCHES (" + std::to_string(_file.singles.size()) + ")");
	const std::vector<const SinglePatch*> singles = sortByProgram(_file.singles);
	const std::size_t rowCount = (singles.size() + COLUMN_COUNT - 1) / COLUMN_COUNT;
	for (std::size_t row = 0; row < rowCount; ++row) {
		std::string line;
		for (std::size_t i = row; i < singles.size(); i += rowCount) {	// read down, then right
			line += "  " + left(twoDigits(singles[i]->program) + " " + readable(singles[i]->name), 12);
		}
		_out << trimEnd(line) << "\n";
	}
}

void PatchPrinter::printMultiList() {
	printTitle("MULTI PATCHES (" + std::to_string(_file.multis.size()) + ")");
	std::set<int> invalid;
	bool hasHeader = false;
	for (const MultiPatch* sorted : sortByProgram(_file.multis)) {
		const MultiPatch& multi = *sorted;
		if (!multi.isValid()) {
			invalid.insert(multi.program);
			continue;
		}
		if (!hasHeader) {
			printHeader("  NO NAME      SYNTH      SINGLES OF THE VOICES   VOICES BY SOURCE (Z: zone, CV, CH: MIDI channel)");
			hasHeader = true;
		}
		std::string singles;
		for (const MultiVoice& voice : multi.voices) {
			if (voice.singlePatch) {
				singles += twoDigits(*voice.singlePatch) + " ";
			}
		}
		if (singles.empty()) {
			singles = "not known";
		}
		_out << "  " << twoDigits(multi.program) << " " << left(readable(multi.name), 10)
			<< left(nameOf(multi.synth), 11) << left(singles, 24) << cut(describeShort(multi), WIDTH - 50) << "\n";
	}
	if (!invalid.empty()) {
		printWarning("Not valid (" + std::to_string(invalid.size()) + "), probably never programmed: "
			+ describeNumbers(invalid, "M"));
	}
}

//----------------------------------------------------------------------------
// Single patch
//----------------------------------------------------------------------------

void PatchPrinter::printSingle(const SinglePatch& patch) {
	printTitle("SINGLE " + twoDigits(patch.program) + " \"" + readable(patch.name) + "\" (Xpander or Matrix-12)");
	if (!patch.problems.empty()) {
		printWarning("Codes that mean nothing, shown with \"?\": " + joinFirst(patch.problems, 6));
	}
	printVcos(patch);
	printLfos(patch);
	printEnvelopes(patch);
	printTracksAndRamps(patch);
	printModulations(patch);
}

void PatchPrinter::printVcos(const SinglePatch& patch) {
	printHeader("  VCO      FREQ  DETUNE    PW   VOL   WAVES                     FREQ FOLLOWS");
	for (std::size_t i = 0; i < patch.vcos.size(); ++i) {
		const Vco& vco = patch.vcos[i];
		_out << "   " << i + 1 << right(vco.freq, 11) << right(withSign(vco.detune), 8)
			<< right(vco.pulseWidth, 6) << right(vco.volume, 6) << "   "
			<< left(namesOf(VCO_WAVE_FLAGS, vco.waves), 26)
			<< namesOf(FIXED_MODULATION_FLAGS, vco.fixedModulations) << "\n";
	}
	const Vcf& vcf = patch.vcf;
	printHeader("  VCF      FREQ     RES  VCA1  VCA2   MODE                      FREQ FOLLOWS");
	_out << right(vcf.freq, 15) << right(vcf.resonance, 8) << right(vcf.vca1, 6) << right(vcf.vca2, 6)
		<< "   " << left(nameOf(FILTER_MODES, vcf.mode), 26)
		<< namesOf(FIXED_MODULATION_FLAGS, vcf.fixedModulations) << "\n";
	const FmLag& fmLag = patch.fmLag;
	printField("FM", "amplitude " + std::to_string(fmLag.fmAmp) + ", to "
		+ nameOf(FM_DESTINATIONS, fmLag.fmDestination));
	printField("LAG", "input " + nameOf(MODULATION_SOURCES, fmLag.lagInput) + ", rate "
		+ std::to_string(fmLag.lagRate) + ", " + describeLagMode(fmLag.lagMode));
}

void PatchPrinter::printLfos(const SinglePatch& patch) {
	printHeader("  LFO     SPEED     AMP   WAVE              LAG   RETRIGGER");
	for (std::size_t i = 0; i < patch.lfos.size(); ++i) {
		const Lfo& lfo = patch.lfos[i];
		const int sampleWave = static_cast<int>(LFO_WAVES.size()) - 1;
		std::string wave = nameOf(LFO_WAVES, lfo.wave);
		if (lfo.wave == sampleWave) {
			wave += " of " + nameOf(MODULATION_SOURCES, lfo.sampledSource);
		}
		std::string retrigger = nameOf(LFO_RETRIGGER_MODES, lfo.retriggerMode);
		if (lfo.retriggerMode != 0) {
			retrigger += " at point " + std::to_string(lfo.retriggerPoint);
		}
		_out << "   " << i + 1 << right(lfo.speed, 11) << right(lfo.amp, 8) << "   " << left(wave, 18)
			<< left((lfo.lag & 1) != 0 ? "ON" : "off", 6) << retrigger << "\n";
	}
}

void PatchPrinter::printEnvelopes(const SinglePatch& patch) {
	printHeader("  ENV  DELAY ATTACK  DECAY SUSTAIN RELEASE   AMP   MODE");
	for (std::size_t i = 0; i < patch.envelopes.size(); ++i) {
		const Envelope& envelope = patch.envelopes[i];
		_out << "   " << i + 1 << right(envelope.delay, 7) << right(envelope.attack, 7)
			<< right(envelope.decay, 7) << right(envelope.sustain, 8) << right(envelope.release, 8)
			<< right(envelope.amp, 6) << "   " << describeEnvelopeFlags(envelope) << "\n";
	}
}

void PatchPrinter::printTracksAndRamps(const SinglePatch& patch) {
	printHeader("  TRACK   INPUT   POINTS 1 TO 5              RAMP    RATE   MODE");
	for (std::size_t i = 0; i < patch.ramps.size(); ++i) {	// 4 ramps, 3 tracks
		std::string line;
		if (i < patch.tracks.size()) {
			const Track& track = patch.tracks[i];
			line = "   " + std::to_string(i + 1) + right(nameOf(MODULATION_SOURCES, track.input), 11) + "  ";
			for (const int point : track.points) {
				line += right(point, 4);
			}
		}
		const Ramp& ramp = patch.ramps[i];
		_out << left(line, 46) << i + 1 << right(ramp.rate, 10) << "   " << describeRampFlags(ramp) << "\n";
	}
}

void PatchPrinter::printModulations(const SinglePatch& patch) {
	constexpr std::size_t COLUMN_COUNT = 3;
	std::vector<std::string> texts;
	for (const Modulation& modulation : patch.modulations) {
		if (modulation.isUsed()) {
			texts.push_back(left(nameOf(MODULATION_SOURCES, modulation.source), 4) + " > "
				+ left(nameOf(MODULATION_DESTINATIONS, modulation.destination), 9)
				+ right(withSign(modulation.amount), 4) + (modulation.isQuantized ? " QUANT" : ""));
		}
	}
	printHeader("  MODULATIONS: " + std::to_string(texts.size()) + " of "
		+ std::to_string(patch.modulations.size()) + " (source > destination, amount)");
	const std::size_t rowCount = (texts.size() + COLUMN_COUNT - 1) / COLUMN_COUNT;
	for (std::size_t row = 0; row < rowCount; ++row) {
		std::string line;
		for (std::size_t i = row; i < texts.size(); i += rowCount) {
			line += "   " + left(texts[i], 29);
		}
		_out << trimEnd(line) << "\n";
	}
}

//----------------------------------------------------------------------------
// Multi patch
//----------------------------------------------------------------------------

void PatchPrinter::printMulti(const MultiPatch& multi) {
	printTitle("MULTI " + twoDigits(multi.program) + " \"" + readable(multi.name) + "\" for "
		+ nameOf(multi.synth));
	if (multi.synth == Synth::Matrix12) {
		printWarning(UNVERIFIED_LAYOUT);
	}
	if (!multi.isValid()) {
		const std::string cause = multi.synth == Synth::Xpander ? "probably never programmed"
			: "never programmed, or the layout is not this one";
		printWarning("NOT VALID, " + cause + ". " + counted(multi.problems.size(), "value")
			+ " that no setting gives: " + joinFirst(multi.problems, 6));
	}
	printVoices(multi);
	printZones(multi);
	printVibrato(multi.vibrato);
	if (multi.isValid()) {	// else there is nothing sensible to say
		printMultiSynthesis(multi);
	}
}

std::string PatchPrinter::describeSingleOf(const MultiVoice& voice) const {
	if (!voice.singlePatch) {
		return "not known";
	}
	if (!PROGRAM_RANGE.contains(*voice.singlePatch)) {
		return "?" + std::to_string(*voice.singlePatch);
	}
	const SinglePatch* single = _file.findSingle(*voice.singlePatch);
	return twoDigits(*voice.singlePatch) + " "
		+ (single != nullptr ? "\"" + readable(single->name) + "\"" : "(not in this file)");
}

void PatchPrinter::printVoices(const MultiPatch& multi) {
	const bool hasDetune = multi.synth == Synth::Matrix12;
	printHeader(std::string("  VOICE  SINGLE PATCH          PLAYED BY    TRANSPOSE  ") + (hasDetune ? "DETUNE  " : "")
		+ "VOLUME  PAN");
	for (std::size_t i = 0; i < multi.voices.size(); ++i) {
		const MultiVoice& voice = multi.voices[i];
		const std::string transpose = TRANSPOSE_RANGE.contains(voice.transpose)
			? withSign(voice.transpose) : "?" + std::to_string(voice.transpose);
		_out << right(static_cast<int>(i) + 1, 5) << "    " << left(describeSingleOf(voice), 22)
			<< left(describe(describeSource(multi.synth, voice.source)), 13) << right(transpose, 9);
		if (hasDetune) {
			const int detune = voice.detune.value_or(0);
			_out << right(DETUNE_RANGE.contains(detune) ? withSign(detune) : "?" + std::to_string(detune), 8);
		}
		_out << right(checked(voice.volume, LEVEL_RANGE), 8) << "  " << describePan(multi, voice.pan) << "\n";
	}
}

void PatchPrinter::printZones(const MultiPatch& multi) {
	const bool hasOptions = multi.synth == Synth::Matrix12;
	printHeader(std::string("  ZONE   INPUT        LOW NOTE    HIGH NOTE   MODE       ") + (hasOptions ? "OPTIONS  " : "")
		+ "VOICES");
	for (std::size_t i = 0; i < multi.zones.size(); ++i) {
		const MultiZone& zone = multi.zones[i];
		std::string voices;
		for (std::size_t v = 0; v < multi.voices.size(); ++v) {
			const VoiceSource source = describeSource(multi.synth, multi.voices[v].source);
			if (source.kind == VoiceSource::Kind::Zone && source.number == static_cast<int>(i) + 1) {
				voices += (voices.empty() ? "" : " ") + std::to_string(v + 1);
			}
		}
		_out << right(static_cast<int>(i) + 1, 5) << "    " << left(describeZoneInput(zone.input), 13)
			<< left(describeNote(zone.low), 12) << left(describeNote(zone.high), 12)
			<< left(nameOf(ZONE_MODES, zone.mode), 11);
		if (hasOptions) {
			_out << left("raw " + std::to_string(zone.options.value_or(0)), 9);
		}
		_out << (voices.empty() ? styled(Style::Dim, "none") : voices) << "\n";
	}
}

void PatchPrinter::printVibrato(const Vibrato& vibrato) {
	const auto describeModulation = [](int source, int amount) {
		return source == 0 ? std::string() : " (moved by " + nameOf(VIBRATO_SOURCES, source) + ", amount "
			+ checked(amount, LEVEL_RANGE) + ")";
	};
	printField("VIBRATO", nameOf(VIBRATO_WAVES, vibrato.wave)
		+ ", speed " + checked(vibrato.speed, LEVEL_RANGE)
		+ describeModulation(vibrato.speedSource, vibrato.speedAmount)
		+ ", amplitude " + checked(vibrato.amp, LEVEL_RANGE)
		+ describeModulation(vibrato.ampSource, vibrato.ampAmount)
		+ ", lag " + (SWITCH_RANGE.contains(vibrato.lag) ? (vibrato.lag != 0 ? "on" : "off")
			: "?" + std::to_string(vibrato.lag)));
}

void PatchPrinter::printMultiSynthesis(const MultiPatch& multi) {
	constexpr std::size_t MAX_RELATION_COUNT = 8;
	printHeader("  IN SHORT");
	const std::vector<Part> parts = findParts(multi);
	for (const Part& part : parts) {
		std::string text = describeVoices(part.voices);
		if (part.source.kind == VoiceSource::Kind::ControlVoltage) {
			text += ", played by the CV input";
		}
		else {
			text += part.channel == Part::ALL_CHANNELS ? ", any MIDI channel"
				: ", MIDI channel " + std::to_string(part.channel);
			text += ", " + describeNotes(part.low, part.high);
		}
		if (part.source.kind == VoiceSource::Kind::Zone) {
			text += ", " + nameOf(ZONE_MODES, multi.zones[static_cast<std::size_t>(part.source.number - 1)].mode);
		}
		printField("  " + describe(part.source), text);
	}
	const std::vector<Relation> relations = findRelations(parts);
	for (std::size_t i = 0; i < relations.size() && i < MAX_RELATION_COUNT; ++i) {
		const Relation& relation = relations[i];
		const std::string both = describe(parts[relation.first].source) + " + " + describe(parts[relation.second].source);
		printField(relation.isLayer ? "  Layer" : "  Split", both + (relation.isLayer
			? ": play together on " + describeNotes(relation.low, relation.high)
			: ": each its own notes"));
	}
	if (relations.size() > MAX_RELATION_COUNT) {
		printField("", "and " + std::to_string(relations.size() - MAX_RELATION_COUNT) + " more layers or splits");
	}
	std::string silentZones;
	for (const int zone : findSilentZones(multi)) {
		silentZones += (silentZones.empty() ? "" : " ") + std::to_string(zone);
	}
	if (!silentZones.empty()) {
		printField("  Silent zones", silentZones + " (no voice)");
	}
}

//----------------------------------------------------------------------------
// Dumps of another size
//----------------------------------------------------------------------------

void PatchPrinter::printUndecoded() {
	constexpr std::size_t VALUES_PER_LINE = 10;
	for (const UndecodedDump& dump : _file.undecoded) {
		printTitle("NOT DECODED");
		printWarning(dump.description + ". The layout is not the known one: here are the values, without meaning.");
		printHeader("  VALUES      +0  +1  +2  +3  +4  +5  +6  +7  +8  +9   AS TEXT");
		for (std::size_t first = 0; first < dump.values.size(); first += VALUES_PER_LINE) {
			std::string numbers;
			std::string text;
			for (std::size_t i = first; i < dump.values.size() && i < first + VALUES_PER_LINE; ++i) {
				numbers += right(dump.values[i], 4);
				text.push_back(static_cast<char>(dump.values[i]));
			}
			_out << right(static_cast<int>(first), 8) << "  " << left(numbers, 4 * VALUES_PER_LINE)
				<< "   " << readable(text) << "\n";
		}
	}
}

//----------------------------------------------------------------------------
// Synthesis
//----------------------------------------------------------------------------

void PatchPrinter::printSynthesis() {
	printTitle("SYNTHESIS");
	printField("File", std::to_string(_file.size) + " bytes, "
		+ counted(_file.messageCount, "system exclusive message"));
	printMultiCounts();
	if (!_file.singles.empty()) {
		std::set<int> doubtful;
		for (const SinglePatch& single : _file.singles) {
			if (!single.problems.empty()) {
				doubtful.insert(single.program);
			}
		}
		printField("Single patches", std::to_string(_file.singles.size()) + ": "
			+ describeNumbers(findPrograms(_file.singles), "S"));
		if (!doubtful.empty()) {
			printField("", std::to_string(doubtful.size()) + " with codes that mean nothing: "
				+ describeNumbers(doubtful, "S"));
		}
		const std::set<int> duplicates = findDuplicates(_file.singles);
		if (!duplicates.empty()) {
			printField("", "several dumps of " + describeNumbers(duplicates, "S") + ": the last one counts");
		}
	}
	printSingleUses();
	printOtherMessages();
}

void PatchPrinter::printMultiCounts() {
	std::set<int> valid;
	std::set<int> invalid;
	std::size_t matrix12Count = 0;
	for (const MultiPatch& multi : _file.multis) {
		(multi.isValid() ? valid : invalid).insert(multi.program);
		matrix12Count += multi.synth == Synth::Matrix12 ? 1 : 0;
	}
	const std::size_t xpanderCount = _file.multis.size() - matrix12Count;

	std::string synth = "Xpander or Matrix-12: a single patch dump does not tell which";
	if (xpanderCount > 0 && matrix12Count > 0) {
		synth = "both: the multi patches come from an Xpander and from a Matrix-12";
	}
	else if (!_file.multis.empty()) {
		synth = std::string(nameOf(_file.multis.front().synth)) + ", told by the multi patches";
	}
	if (!_file.multis.empty() || !_file.singles.empty()) {
		printField("Synthesizer", synth);
	}
	if (_file.multis.empty()) {
		return;
	}
	printField("Multi patches", std::to_string(_file.multis.size()) + ": " + std::to_string(xpanderCount)
		+ " for Xpander, " + std::to_string(matrix12Count) + " for Matrix-12"
		+ (matrix12Count > 0 ? " (unverified layout)" : ""));
	if (!valid.empty()) {
		printField("", "valid: " + describeNumbers(valid, "M"));
	}
	if (!invalid.empty()) {
		printField("", "not valid, probably never programmed: " + describeNumbers(invalid, "M"));
	}
	const std::set<int> duplicates = findDuplicates(_file.multis);
	if (!duplicates.empty()) {
		printField("", "several dumps of " + describeNumbers(duplicates, "M"));
	}
}

void PatchPrinter::printSingleUses() {
	if (_file.multis.empty()) {
		return;
	}
	const SingleUses uses = findSingleUses(_file);
	if (uses.multisBySingle.empty()) {
		printField("Singles used", "not known: no multi patch of this file tells it");
		return;
	}
	std::string label = "Singles used";
	for (const auto& [program, multis] : uses.multisBySingle) {
		if (const SinglePatch* single = _file.findSingle(program)) {
			printField(label, "S" + twoDigits(program) + " \"" + readable(single->name) + "\" by "
				+ describeNumbers(multis, "M"));
			label.clear();
		}
	}
	if (!uses.missing.empty()) {
		printField("Singles missing", std::to_string(uses.missing.size()) + " used but not in this file: "
			+ describeNumbers(uses.missing, "S"));
	}
	if (!uses.unused.empty()) {
		printField("Singles unused", std::to_string(uses.unused.size()) + " used by no valid multi patch: "
			+ describeNumbers(uses.unused, "S"));
	}
}

void PatchPrinter::printOtherMessages() {
	std::string text;
	const auto add = [&text](std::size_t count, const std::string& what) {
		if (count > 0) {
			text += (text.empty() ? "" : ", ") + std::to_string(count) + " " + what;
		}
	};
	add(_file.otherOberheimMessages, "Oberheim message(s) other than patch dumps");
	add(_file.foreignMessages, "message(s) of other makers");
	add(_file.strayBytes, "byte(s) outside of the messages");
	printField("Skipped", text.empty() ? "nothing" : text);
	if (_file.missingEnds > 0) {
		printWarning(counted(_file.missingEnds, "dump") + " decoded although the last byte F7 is missing");
	}
	constexpr std::size_t MAX_LINE_COUNT = 10;
	for (std::size_t i = 0; i < _file.truncated.size() && i < MAX_LINE_COUNT; ++i) {
		printWarning("Truncated: " + _file.truncated[i]);
	}
	if (_file.truncated.size() > MAX_LINE_COUNT) {
		printWarning("and " + std::to_string(_file.truncated.size() - MAX_LINE_COUNT) + " more truncated messages");
	}
	for (std::size_t i = 0; i < _file.undecoded.size() && i < MAX_LINE_COUNT; ++i) {
		printWarning("Not decoded, wrong size: " + _file.undecoded[i].description);
	}
	if (_file.undecoded.size() > MAX_LINE_COUNT) {
		printWarning("and " + std::to_string(_file.undecoded.size() - MAX_LINE_COUNT) + " more of a wrong size");
	}
}

}	// namespace xpander
