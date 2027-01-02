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
// Export to a web page: see HtmlExport.h
//
// Unlike the other files, this one is written for speed, not as an example. All
// the JSON goes into a single buffer, without any temporary text.
//
// Implements FTR-WEB-001
//============================================================================

#include "HtmlExport.h"
#include "PatchAnalysis.h"

#include <charconv>
#include <cstdio>
#include <memory>
#include <string_view>

//============================================================================
// 1. JSON
//============================================================================

namespace {

// Keys and fixed texts are trusted, and written as they are. Only text() escapes.
// Each value ends with a comma, which close() overwrites: no state to keep.
// RQ-WEB-001, DEC-WEB-003
class JsonWriter {
public:
	// RQ-WEB-001
	explicit JsonWriter(std::size_t capacity) { buffer.reserve(capacity); }

	// RQ-WEB-001
	void open(char bracket) { buffer += bracket; }
	// RQ-WEB-001
	void open(std::string_view key, char bracket) { writeKey(key); buffer += bracket; }
	// RQ-WEB-001
	void close(char bracket) {
		if (buffer.back() == ',') {
			buffer.back() = bracket;
		}
		else {
			buffer += bracket;
		}
		buffer += ',';
	}

	// RQ-WEB-001
	void number(int value) {
		char digits[12];
		const std::to_chars_result result = std::to_chars(digits, digits + sizeof(digits), value);
		*result.ptr = ',';
		buffer.append(digits, static_cast<std::size_t>(result.ptr - digits) + 1);
	}
	// RQ-WEB-001
	void number(std::string_view key, int value) { writeKey(key); number(value); }
	// RQ-WEB-001
	void boolean(std::string_view key, bool value) { writeKey(key); buffer += value ? "true," : "false,"; }

	// Names come from the file and may hold any byte. "<" could end the script of the
	// page. Runs of plain characters are copied at once.
	// RQ-WEB-002
	void text(std::string_view value) {
		static const char HEX[] = "0123456789abcdef";
		buffer += '"';
		std::size_t start = 0;
		for (std::size_t i = 0; i < value.size(); i++) {
			const unsigned char code = static_cast<unsigned char>(value[i]);
			if (code >= 0x20 && code <= 0x7E && code != '"' && code != '\\' && code != '<') {
				continue;
			}
			buffer.append(value.data() + start, i - start);
			const char escaped[6] = {'\\', 'u', '0', '0', HEX[code >> 4], HEX[code & 15]};
			buffer.append(escaped, sizeof(escaped));
			start = i + 1;
		}
		buffer.append(value.data() + start, value.size() - start);
		buffer += "\",";
	}
	// RQ-WEB-002
	void text(std::string_view key, std::string_view value) { writeKey(key); text(value); }

	// The name of a code. The names of the lists hold nothing to escape.
	// RQ-WEB-001
	void code(std::string_view key, const std::vector<std::string>& names, int value) {
		writeKey(key);
		if (value >= 0 && static_cast<std::size_t>(value) < names.size()) {
			buffer += '"';
			buffer += names[static_cast<std::size_t>(value)];
			buffer += "\",";
		}
		else {
			text(nameOf(names, value));
		}
	}

	// RQ-WEB-001
	void texts(std::string_view key, const std::vector<std::string>& values) {
		open(key, '[');
		for (const std::string& value : values) {
			text(value);
		}
		close(']');
	}

	// The names of the bits that are set, "names" going from bit 0
	// RQ-WEB-001
	template <std::size_t COUNT>
	void bits(std::string_view key, int value, const std::string_view (&names)[COUNT]) {
		open(key, '[');
		for (std::size_t i = 0; i < COUNT; i++) {
			if (((value >> i) & 1) != 0 && !names[i].empty()) {
				buffer += '"';
				buffer += names[i];
				buffer += "\",";
			}
		}
		close(']');
	}

	// The whole JSON, without its last comma
	// RQ-WEB-001
	std::string finish() {
		buffer.pop_back();
		return std::move(buffer);
	}

private:
	// RQ-WEB-001
	void writeKey(std::string_view key) {
		buffer += '"';
		buffer += key;
		buffer += "\":";
	}
	std::string buffer;
};

// From bit 0, in the order of the constants of XpanderSysEx.h
constexpr std::string_view FOLLOW_BITS[] = {"KBD", "LAG", "LEV1", "VIB"};
constexpr std::string_view WAVE_BITS[] = {"TRI", "SAW", "PULSE", "SYNC", "NOISE"};
constexpr std::string_view LAG_BITS[] = {"LEGATO", "EXPO", "EQUAL TIME"};
constexpr std::string_view ENVELOPE_BITS[] = {"RESET", "", "MULTI", "GATED", "EXTRIG", "LFOTRIG", "DADR", "FREERUN"};
constexpr std::string_view RAMP_BITS[] = {"GATED", "LFOTRIG", "EXTRIG", "MULTI"};
static_assert(FOLLOW_VIBRATO == 1 << 3 && VCO_NOISE == 1 << 4 && LAG_EQUAL_TIME == 1 << 2);
static_assert(ENVELOPE_MULTI == 1 << 2 && ENVELOPE_LFOTRIG == 1 << 5 && ENVELOPE_FREERUN == 1 << 7 && RAMP_MULTI == 1 << 3);

// Enough for one patch of each kind, so that the buffer never has to grow
constexpr std::size_t SINGLE_JSON_SIZE = 5000;
constexpr std::size_t MULTI_JSON_SIZE = 4500;

//============================================================================
// 2. PATCHES
//============================================================================

// RQ-WEB-001
void writeSingle(JsonWriter& json, const SinglePatch& patch) {
	json.open('{');
	json.number("program", patch.program);
	json.text("name", patch.name);
	json.texts("problems", patch.problems);

	json.open("vcos", '[');
	for (const Vco& vco : patch.vcos) {
		json.open('{');
		json.number("frequency", vco.frequency);
		json.number("detune", vco.detune);
		json.number("pulseWidth", vco.pulseWidth);
		json.number("volume", vco.volume);
		json.bits("waves", vco.waves, WAVE_BITS);
		json.bits("follows", vco.follows, FOLLOW_BITS);
		json.close('}');
	}
	json.close(']');

	json.open("vcf", '{');
	json.number("frequency", patch.vcf.frequency);
	json.number("resonance", patch.vcf.resonance);
	json.code("mode", FILTER_MODES, patch.vcf.mode);
	json.number("vca1", patch.vcf.vca1);
	json.number("vca2", patch.vcf.vca2);
	json.bits("follows", patch.vcf.follows, FOLLOW_BITS);
	json.close('}');

	json.open("fm", '{');
	json.number("amplitude", patch.fmLag.fmAmplitude);
	json.code("destination", FM_DESTINATIONS, patch.fmLag.fmDestination);
	json.close('}');

	json.open("lag", '{');
	json.code("input", MODULATION_SOURCES, patch.fmLag.lagInput);
	json.number("rate", patch.fmLag.lagRate);
	json.bits("modes", patch.fmLag.lagMode, LAG_BITS);
	json.close('}');

	json.open("lfos", '[');
	for (const Lfo& lfo : patch.lfos) {
		json.open('{');
		json.number("speed", lfo.speed);
		json.number("amplitude", lfo.amplitude);
		json.code("wave", LFO_WAVES, lfo.wave);
		json.code("sampledSource", MODULATION_SOURCES, lfo.sampledSource);
		json.boolean("lag", (lfo.lag & 1) != 0);
		json.code("retrigger", LFO_RETRIGGER_MODES, lfo.retriggerMode);
		json.number("retriggerPoint", lfo.retriggerPoint);
		json.close('}');
	}
	json.close(']');

	json.open("envelopes", '[');
	for (const Envelope& envelope : patch.envelopes) {
		json.open('{');
		json.number("delay", envelope.delay);
		json.number("attack", envelope.attack);
		json.number("decay", envelope.decay);
		json.number("sustain", envelope.sustain);
		json.number("release", envelope.release);
		json.number("amplitude", envelope.amplitude);
		json.bits("modes", envelope.flags, ENVELOPE_BITS);
		json.code("triggerLfo", TRIGGER_LFOS, envelope.triggerLfo);
		json.close('}');
	}
	json.close(']');

	json.open("tracks", '[');
	for (const Track& track : patch.tracks) {
		json.open('{');
		json.code("input", MODULATION_SOURCES, track.input);
		json.open("points", '[');
		for (int point : track.points) {
			json.number(point);
		}
		json.close(']');
		json.close('}');
	}
	json.close(']');

	json.open("ramps", '[');
	for (const Ramp& ramp : patch.ramps) {
		json.open('{');
		json.number("rate", ramp.rate);
		json.bits("modes", ramp.flags, RAMP_BITS);
		json.code("triggerLfo", TRIGGER_LFOS, ramp.triggerLfo);
		json.close('}');
	}
	json.close(']');

	json.open("modulations", '[');
	for (const Modulation& modulation : patch.modulations) {
		if (modulation.isUsed) {
			json.open('{');
			json.code("source", MODULATION_SOURCES, modulation.source);
			json.code("destination", MODULATION_DESTINATIONS, modulation.destination);
			json.number("amount", modulation.amount);
			json.boolean("quantized", modulation.isQuantized);
			json.close('}');
		}
	}
	json.close(']');
	json.close('}');
}

// RQ-WEB-001
void writeSource(JsonWriter& json, const VoiceSource& source) {
	std::string_view kind = "invalid";
	switch (source.kind) {
		case SourceKind::Zone: kind = "zone"; break;
		case SourceKind::ControlVoltage: kind = "cv"; break;
		case SourceKind::MidiChannel: kind = "midi"; break;
		case SourceKind::Invalid: break;
	}
	json.open("source", '{');
	json.text("kind", kind);
	json.number("number", source.number);
	json.close('}');
}

// RQ-WEB-001
void writeMulti(JsonWriter& json, const MultiPatch& patch) {
	json.open('{');
	json.number("program", patch.program);
	json.text("name", patch.name);
	json.text("synth", patch.synth == Synth::Matrix12 ? "Matrix-12" : "Xpander");
	json.texts("problems", patch.problems);

	json.open("voices", '[');
	for (const MultiVoice& voice : patch.voices) {
		json.open('{');
		json.number("single", voice.singlePatch);
		writeSource(json, voice.source);
		json.number("transpose", voice.transpose);
		json.number("detune", voice.detune);
		json.number("volume", voice.volume);
		json.number("pan", voice.pan);
		json.close('}');
	}
	json.close(']');

	json.open("zones", '[');
	for (const MultiZone& zone : patch.zones) {
		json.open('{');
		json.number("input", zone.input);
		json.number("low", zone.lowNote);
		json.number("high", zone.highNote);
		json.code("mode", ZONE_MODES, zone.mode);
		json.number("options", zone.options);
		json.close('}');
	}
	json.close(']');

	json.open("vibrato", '{');
	json.code("wave", VIBRATO_WAVES, patch.vibrato.wave);
	json.number("speed", patch.vibrato.speed);
	json.number("amplitude", patch.vibrato.amplitude);
	json.number("lag", patch.vibrato.lag);
	json.code("speedSource", VIBRATO_SOURCES, patch.vibrato.speedSource);
	json.number("speedAmount", patch.vibrato.speedAmount);
	json.code("amplitudeSource", VIBRATO_SOURCES, patch.vibrato.amplitudeSource);
	json.number("amplitudeAmount", patch.vibrato.amplitudeAmount);
	json.close('}');

	// As in the console: the parts of a patch with problems are not worth a comment
	std::vector<Part> parts;
	if (patch.problems.empty()) {
		parts = findParts(patch);
	}
	json.open("parts", '[');
	for (const Part& part : parts) {
		json.open('{');
		writeSource(json, part.source);
		json.number("channel", part.channel);
		json.number("low", part.lowNote);
		json.number("high", part.highNote);
		json.open("voices", '[');
		for (int voice : part.voices) {
			json.number(voice);
		}
		json.close(']');
		json.close('}');
	}
	json.close(']');
	json.open("relations", '[');
	for (const Relation& relation : findRelations(parts)) {
		json.open('{');
		json.number("first", relation.firstPart);
		json.number("second", relation.secondPart);
		json.boolean("isLayer", relation.isLayer);
		json.number("low", relation.lowNote);
		json.number("high", relation.highNote);
		json.close('}');
	}
	json.close(']');
	json.close('}');
}

}	// namespace

// RQ-WEB-001, DEC-WEB-003
std::string toJson(const SysExFile& file, const std::string& title) {
	JsonWriter json(4096 + SINGLE_JSON_SIZE * file.singles.size() + MULTI_JSON_SIZE * file.multis.size());
	json.open('{');
	json.text("title", title);
	json.number("byteCount", file.byteCount);
	json.number("messageCount", file.messageCount);
	json.number("otherOberheimCount", file.otherOberheimCount);
	json.number("otherMakerCount", file.otherMakerCount);
	json.number("strayByteCount", file.strayByteCount);
	json.number("missingEndCount", file.missingEndCount);
	json.texts("truncated", file.truncated);
	json.open("undecoded", '[');
	for (const UndecodedDump& dump : file.undecoded) {
		json.text(dump.description);
	}
	json.close(']');
	json.texts("modulationSources", MODULATION_SOURCES);
	json.texts("modulationDestinations", MODULATION_DESTINATIONS);
	json.texts("filterModes", FILTER_MODES);
	json.open("singles", '[');
	for (const SinglePatch& single : file.singles) {
		writeSingle(json, single);
	}
	json.close(']');
	json.open("multis", '[');
	for (const MultiPatch& multi : file.multis) {
		writeMulti(json, multi);
	}
	json.close(']');
	json.close('}');
	return json.finish();
}

//============================================================================
// 3. PAGE
//============================================================================

namespace {
// RQ-WEB-003
struct FileCloser {
	// RQ-WEB-003
	void operator()(std::FILE* file) const { std::fclose(file); }
};
typedef std::unique_ptr<std::FILE, FileCloser> FileHandle;
}

// The template is read in one block, then written in two around the JSON: the page
// is never assembled in memory
// RQ-WEB-003, DEC-WEB-001
std::string writeHtml(const std::string& templateName, const std::string& pageName, const std::string& json) {
	constexpr std::string_view MARK = "@PATCH_DATA@";

	const FileHandle input(std::fopen(templateName.c_str(), "rb"));
	long size = -1;
	if (input && std::fseek(input.get(), 0, SEEK_END) == 0) {
		size = std::ftell(input.get());
		std::rewind(input.get());
	}
	if (size < 0) {
		return "cannot read " + templateName + ". It is made by the CMake build, next to the program";
	}
	std::string content(static_cast<std::size_t>(size), '\0');
	content.resize(std::fread(content.data(), 1, content.size(), input.get()));

	const std::string_view page = content;
	const std::size_t place = page.find(MARK);
	if (place == std::string_view::npos) {
		return templateName + " is not the page of this program";
	}

	FileHandle output(std::fopen(pageName.c_str(), "wb"));
	bool isWritten = output != nullptr;
	if (isWritten) {
		std::setvbuf(output.get(), nullptr, _IONBF, 0);	// three large blocks: no copy needed
		for (const std::string_view part : {page.substr(0, place), std::string_view(json), page.substr(place + MARK.size())}) {
			isWritten = isWritten && std::fwrite(part.data(), 1, part.size(), output.get()) == part.size();
		}
		isWritten = std::fclose(output.release()) == 0 && isWritten;
	}
	if (!isWritten) {
		return "cannot write " + pageName;
	}
	return "";
}
