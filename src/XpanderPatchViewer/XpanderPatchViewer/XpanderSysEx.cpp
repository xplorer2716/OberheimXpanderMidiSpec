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

// Decoding of the patch dumps: see XpanderSysEx.h

#include "XpanderSysEx.h"

#include <algorithm>

namespace xpander {

namespace {

// Reads the values of a dump one after the other, in the order of its layout.
// The size of the dump is checked before: it never reads past the end.
class ValueReader {
public:
	explicit ValueReader(const std::vector<int>& values) : _values(values) {}

	int next() { return _values.at(_position++); }

	// 8 bits, two's complement
	int nextSigned() {
		const int value = next();
		return value > 127 ? value - 256 : value;
	}

	std::string nextName() {
		std::string name;
		for (std::size_t i = 0; i < NAME_LENGTH; ++i) {
			name.push_back(static_cast<char>(next()));
		}
		return name;
	}

private:
	const std::vector<int>& _values;
	std::size_t _position = 0;
};

// Lists the values that are out of their range
class Checker {
public:
	explicit Checker(std::vector<std::string>& problems) : _problems(problems) {}

	void check(const std::string& what, int value, Range range) {
		if (!range.contains(value)) {
			_problems.push_back(what + " " + std::to_string(value));
		}
	}

	template <std::size_t N>
	void check(const std::string& what, int value, const std::array<const char*, N>& names) {
		check(what, value, Range{0, static_cast<int>(names.size()) - 1});
	}

	void checkName(const std::string& name) {
		const bool isReadable = std::all_of(name.begin(), name.end(), [](char character) {
			return NAME_RANGE.contains(static_cast<unsigned char>(character));
		});
		if (!isReadable) {
			_problems.push_back("name");
		}
	}

private:
	std::vector<std::string>& _problems;
};

std::string numbered(const char* what, std::size_t index) {
	return what + std::to_string(index + 1);
}

//----------------------------------------------------------------------------
// Single patch
//----------------------------------------------------------------------------

Modulation readModulation(ValueReader& reader) {
	Modulation modulation{};
	modulation.source = reader.next();
	// bits 0-5: amount, bit 6: sign, bit 7: quantize
	const int packed = reader.next();
	modulation.amount = (packed & 0x40) != 0 ? -(packed & 0x3F) : packed & 0x3F;
	modulation.isQuantized = (packed & 0x80) != 0;
	modulation.destination = reader.next();
	return modulation;
}

void checkSingle(SinglePatch& patch) {
	Checker checker(patch.problems);
	checker.check("VCF mode", patch.vcf.mode, FILTER_MODES);
	checker.check("FM destination", patch.fmLag.fmDestination, FM_DESTINATIONS);
	checker.check("LAG input", patch.fmLag.lagInput, MODULATION_SOURCES);
	for (std::size_t i = 0; i < patch.lfos.size(); ++i) {
		const std::string lfo = numbered("LFO", i);
		checker.check(lfo + " retrigger mode", patch.lfos[i].retriggerMode, LFO_RETRIGGER_MODES);
		checker.check(lfo + " wave", patch.lfos[i].wave, LFO_WAVES);
		checker.check(lfo + " sampled source", patch.lfos[i].sampledSource, MODULATION_SOURCES);
	}
	for (std::size_t i = 0; i < patch.envelopes.size(); ++i) {
		checker.check(numbered("ENV", i) + " LFO trigger", patch.envelopes[i].triggerLfo, LFO_TRIGGER_SOURCES);
	}
	for (std::size_t i = 0; i < patch.tracks.size(); ++i) {
		checker.check(numbered("TRACK", i) + " input", patch.tracks[i].input, MODULATION_SOURCES);
	}
	for (std::size_t i = 0; i < patch.ramps.size(); ++i) {
		checker.check(numbered("RAMP", i) + " LFO trigger", patch.ramps[i].triggerLfo, LFO_TRIGGER_SOURCES);
	}
	checker.checkName(patch.name);
}

SinglePatch decodeSingle(int program, const std::vector<int>& values) {
	ValueReader reader(values);
	SinglePatch patch;
	patch.program = program;
	for (Vco& vco : patch.vcos) {
		vco.freq = reader.next();
		vco.detune = reader.nextSigned();
		vco.pulseWidth = reader.next();
		vco.volume = reader.next();
		vco.fixedModulations = reader.next();
		vco.waves = reader.next();
	}
	patch.vcf.freq = reader.next();
	patch.vcf.resonance = reader.next();
	patch.vcf.mode = reader.next();
	patch.vcf.vca1 = reader.next();
	patch.vcf.vca2 = reader.next();
	patch.vcf.fixedModulations = reader.next();
	patch.fmLag.fmAmp = reader.next();
	patch.fmLag.fmDestination = reader.next();
	patch.fmLag.lagInput = reader.next();
	patch.fmLag.lagRate = reader.next();
	patch.fmLag.lagMode = reader.next();
	for (Lfo& lfo : patch.lfos) {
		lfo.speed = reader.next();
		lfo.retriggerMode = reader.next();
		lfo.lag = reader.next();
		lfo.wave = reader.next();
		lfo.retriggerPoint = reader.next();
		lfo.sampledSource = reader.next();
		lfo.amp = reader.next();
	}
	for (Envelope& envelope : patch.envelopes) {
		envelope.flags = reader.next();
		envelope.triggerLfo = reader.next();
		envelope.delay = reader.next();
		envelope.attack = reader.next();
		envelope.decay = reader.next();
		envelope.sustain = reader.next();
		envelope.release = reader.next();
		envelope.amp = reader.next();
	}
	for (Track& track : patch.tracks) {
		track.input = reader.next();
		for (int& point : track.points) {
			point = reader.next();
		}
	}
	for (Ramp& ramp : patch.ramps) {
		ramp.rate = reader.next();
		ramp.flags = reader.next();
		ramp.triggerLfo = reader.next();
	}
	for (Modulation& modulation : patch.modulations) {
		modulation = readModulation(reader);
	}
	patch.name = reader.nextName();
	checkSingle(patch);
	return patch;
}

//----------------------------------------------------------------------------
// Multi patch
//----------------------------------------------------------------------------

Vibrato readVibrato(ValueReader& reader) {
	Vibrato vibrato;
	vibrato.speed = reader.next();
	vibrato.lag = reader.next();
	vibrato.wave = reader.next();
	vibrato.amp = reader.next();
	vibrato.speedSource = reader.next();	// the two sources,
	vibrato.ampSource = reader.next();
	vibrato.speedAmount = reader.next();	// then the two amounts
	vibrato.ampAmount = reader.next();
	return vibrato;
}

// Layout measured on an Xpander. Voices and zones are stored field by field.
void readXpanderMulti(ValueReader& reader, MultiPatch& multi) {
	multi.voices.resize(6);
	multi.zones.resize(3);
	for (MultiVoice& voice : multi.voices) { voice.transpose = reader.nextSigned(); }
	for (MultiVoice& voice : multi.voices) { voice.volume = reader.next(); }
	for (MultiVoice& voice : multi.voices) { voice.pan = reader.next(); }
	multi.vibrato = readVibrato(reader);
	for (MultiVoice& voice : multi.voices) { voice.source = reader.next(); }
	for (MultiZone& zone : multi.zones) { zone.input = reader.next(); }
	for (MultiZone& zone : multi.zones) {
		zone.low = reader.next();
		zone.high = reader.next();
	}
	for (MultiZone& zone : multi.zones) { zone.mode = reader.next(); }
	for (MultiVoice& voice : multi.voices) { voice.singlePatch = reader.next(); }
	multi.name = reader.nextName();
}

// ASSUMED layout: the untested structure of the original specification. No real
// dump of a Matrix-12 was ever seen here, and the similar structure given for the
// Xpander was wrong. The single patch of each voice has no place in it, though a
// multi patch must hold it.
void readMatrix12Multi(ValueReader& reader, MultiPatch& multi) {
	constexpr std::size_t VOICES_PER_BANK = 6;
	multi.voices.resize(2 * VOICES_PER_BANK);
	multi.zones.resize(6);
	for (std::size_t first = 0; first < multi.voices.size(); first += VOICES_PER_BANK) {
		const std::size_t end = first + VOICES_PER_BANK;
		for (std::size_t i = first; i < end; ++i) { multi.voices[i].transpose = reader.nextSigned(); }
		for (std::size_t i = first; i < end; ++i) { multi.voices[i].volume = reader.next(); }
		for (std::size_t i = first; i < end; ++i) { multi.voices[i].pan = reader.next(); }
		for (std::size_t i = first; i < end; ++i) { multi.voices[i].detune = reader.nextSigned(); }
		for (std::size_t i = first; i < end; ++i) { multi.voices[i].source = reader.next(); }
	}
	multi.vibrato = readVibrato(reader);
	for (MultiZone& zone : multi.zones) {
		zone.input = reader.next();
		zone.low = reader.next();
		zone.high = reader.next();
		zone.mode = reader.next();
		zone.options = reader.next();
	}
	multi.name = reader.nextName();
}

void checkMulti(MultiPatch& multi) {
	Checker checker(multi.problems);
	for (std::size_t i = 0; i < multi.voices.size(); ++i) {
		const MultiVoice& voice = multi.voices[i];
		const std::string name = numbered("voice ", i);
		checker.check(name + " transpose", voice.transpose, TRANSPOSE_RANGE);
		checker.check(name + " volume", voice.volume, LEVEL_RANGE);
		checker.check(name + " pan", voice.pan, PAN_POSITIONS);
		if (describeSource(multi.synth, voice.source).kind == VoiceSource::Kind::Invalid) {
			multi.problems.push_back(name + " source " + std::to_string(voice.source));
		}
		if (voice.detune) {
			checker.check(name + " detune", *voice.detune, DETUNE_RANGE);
		}
		if (voice.singlePatch) {
			checker.check(name + " single patch", *voice.singlePatch, PROGRAM_RANGE);
		}
	}
	const Vibrato& vibrato = multi.vibrato;
	checker.check("vibrato speed", vibrato.speed, LEVEL_RANGE);
	checker.check("vibrato lag", vibrato.lag, SWITCH_RANGE);
	checker.check("vibrato wave", vibrato.wave, VIBRATO_WAVES);
	checker.check("vibrato amplitude", vibrato.amp, LEVEL_RANGE);
	checker.check("vibrato speed source", vibrato.speedSource, VIBRATO_SOURCES);
	checker.check("vibrato amplitude source", vibrato.ampSource, VIBRATO_SOURCES);
	checker.check("vibrato speed amount", vibrato.speedAmount, LEVEL_RANGE);
	checker.check("vibrato amplitude amount", vibrato.ampAmount, LEVEL_RANGE);
	for (std::size_t i = 0; i < multi.zones.size(); ++i) {
		const MultiZone& zone = multi.zones[i];
		const std::string name = numbered("zone ", i);
		checker.check(name + " input", zone.input, ZONE_INPUT_RANGE);
		checker.check(name + " low limit", zone.low, NOTE_RANGE);
		checker.check(name + " high limit", zone.high, NOTE_RANGE);
		checker.check(name + " mode", zone.mode, ZONE_MODES);
		if (zone.low > zone.high) {	// the panel never allows it
			multi.problems.push_back(name + " low limit above the high one");
		}
	}
	checker.checkName(multi.name);
}

MultiPatch decodeMulti(Synth synth, int program, const std::vector<int>& values) {
	ValueReader reader(values);
	MultiPatch multi;
	multi.synth = synth;
	multi.program = program;
	if (synth == Synth::Xpander) {
		readXpanderMulti(reader, multi);
	}
	else {
		readMatrix12Multi(reader, multi);
	}
	checkMulti(multi);
	return multi;
}

//----------------------------------------------------------------------------
// Messages of a file
//----------------------------------------------------------------------------

struct Message {
	std::size_t offset = 0;	// of its F0, in the file
	Bytes bytes;			// from F0 to the last data byte, without F7
	bool hasEnd = false;	// F7 was there
};

// Cuts a file into system exclusive messages. Any status byte but the real time
// ones (F8 to FF), which may come inside a message, ends the message before it.
std::vector<Message> splitMessages(const Bytes& bytes, std::size_t& strayBytes) {
	std::vector<Message> messages;
	bool isInside = false;
	for (std::size_t i = 0; i < bytes.size(); ++i) {
		const std::uint8_t byte = bytes[i];
		if (byte == SYSEX_START) {
			messages.push_back({i, {byte}, false});
			isInside = true;
		}
		else if (isInside && byte == SYSEX_END) {
			messages.back().hasEnd = true;
			isInside = false;
		}
		else if (isInside && byte < 0x80) {
			messages.back().bytes.push_back(byte);
		}
		else {
			++strayBytes;
			if (byte < 0xF8) {
				isInside = false;
			}
		}
	}
	return messages;
}

// What the header of a message announces
struct DumpKind {
	const char* description;
	bool isSingle;
	Synth synth;	// for a multi patch
	std::size_t valueCount;
};

std::optional<DumpKind> identifyDump(const Bytes& bytes) {
	if (bytes.size() < DUMP_HEADER_LENGTH || bytes[1] != OBERHEIM_ID || bytes[3] != COMMAND_PROGRAM_DUMP) {
		return std::nullopt;
	}
	const std::uint8_t device = bytes[2];
	const std::uint8_t type = bytes[4];
	if (device == DEVICE_COMMON && type == TYPE_SINGLE) {
		return DumpKind{"single patch", true, Synth::Xpander, SINGLE_VALUE_COUNT};
	}
	if (device == DEVICE_COMMON && type == TYPE_MULTI) {
		return DumpKind{"Xpander multi patch", false, Synth::Xpander, XPANDER_MULTI_VALUE_COUNT};
	}
	if (device == DEVICE_MATRIX12_MULTI && type == TYPE_MULTI) {
		return DumpKind{"Matrix-12 multi patch", false, Synth::Matrix12, MATRIX12_MULTI_VALUE_COUNT};
	}
	return std::nullopt;
}

std::vector<int> unpackValues(const Bytes& bytes) {
	std::vector<int> values;
	for (std::size_t i = DUMP_HEADER_LENGTH; i + 1 < bytes.size(); i += 2) {
		values.push_back(unpack(bytes[i], bytes[i + 1]));
	}
	return values;
}

void addMessage(SysExFile& file, const Message& message) {
	const Bytes& bytes = message.bytes;
	const std::optional<DumpKind> kind = identifyDump(bytes);
	const std::size_t length = bytes.size() + (message.hasEnd ? 1 : 0);

	if (!kind) {
		if (!message.hasEnd) {
			file.truncated.push_back("message at byte " + std::to_string(message.offset)
				+ ": " + std::to_string(length) + " bytes, no end");
		}
		else if (bytes.size() > 1 && bytes[1] == OBERHEIM_ID) {
			++file.otherOberheimMessages;
		}
		else {
			++file.foreignMessages;
		}
		return;
	}

	const int program = bytes[5];
	const std::size_t expectedLength = dumpLength(kind->valueCount);
	const std::string description = std::string(kind->description) + " " + std::to_string(program)
		+ " at byte " + std::to_string(message.offset) + ": " + std::to_string(length)
		+ " bytes, " + std::to_string(expectedLength) + " expected";

	if (bytes.size() + 1 != expectedLength) {
		if (message.hasEnd) {
			file.undecoded.push_back({message.offset, description, unpackValues(bytes)});
		}
		else {
			file.truncated.push_back(description);
		}
		return;
	}
	if (!message.hasEnd) {
		++file.missingEnds;
	}
	const std::vector<int> values = unpackValues(bytes);
	if (kind->isSingle) {
		file.singles.push_back(decodeSingle(program, values));
	}
	else {
		file.multis.push_back(decodeMulti(kind->synth, program, values));
	}
}

}	// namespace

VoiceSource describeSource(Synth synth, int source) {
	using Kind = VoiceSource::Kind;
	constexpr int CHANNEL_COUNT = 16;
	const int zoneCount = synth == Synth::Xpander ? 3 : 6;
	const int voltageCount = synth == Synth::Xpander ? 6 : 0;	// no CV input on the Matrix-12

	int number = source;
	if (number < 0) {
		return {Kind::Invalid, source};
	}
	if (number < zoneCount) {
		return {Kind::Zone, number + 1};
	}
	number -= zoneCount;
	if (number < voltageCount) {
		return {Kind::ControlVoltage, number + 1};
	}
	number -= voltageCount;
	if (number < CHANNEL_COUNT) {
		return {Kind::MidiChannel, number + 1};
	}
	return {Kind::Invalid, source};
}

const SinglePatch* SysExFile::findSingle(int program) const {
	const auto found = std::find_if(singles.rbegin(), singles.rend(),
		[program](const SinglePatch& single) { return single.program == program; });
	return found == singles.rend() ? nullptr : &*found;
}

SysExFile decodeFile(const Bytes& bytes) {
	SysExFile file;
	file.size = bytes.size();
	const std::vector<Message> messages = splitMessages(bytes, file.strayBytes);
	file.messageCount = messages.size();
	for (const Message& message : messages) {
		addMessage(file, message);
	}
	return file;
}

}	// namespace xpander
