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
// Patch dumps of the Oberheim Xpander and Matrix-12: constants, value names,
// decoded structures and decoding functions. Nothing here displays anything.
//
// The format is described in the README.md of the repository:
// https://github.com/xplorer2716/OberheimXpanderMidiSpec
//
// Portable C++17, no dependency.
//
// CURRENT VERSION IS: 2.0
// 2.0
// - multi patches: Xpander (layout measured on one instrument) and
//   Matrix-12 (layout ASSUMED, never checked against a real dump)
// - the untested multi patch structures that stood here as comments are gone:
//   the one of the Xpander was wrong (see the README)
// - portable C++17, decoding separated from display
// - codes out of range no longer read outside the name tables
// 1.2
// - reviewed amount/sign/quantize modulation entries decoding
// 1.1
// - modulation destinations names were shown as sources
// - wrong modulation amount when quantized modulations were defined.
// 1.0
// - first release
//============================================================================

#ifndef XPANDER_SYSEX_H
#define XPANDER_SYSEX_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace xpander {

using Bytes = std::vector<std::uint8_t>;

//============================================================================
// MESSAGES
//============================================================================
// A patch dump: F0 10 <device> 01 <type> <program> <data> F7
// Each value of <data> takes two bytes: bits 0 to 6, then bit 7.

constexpr std::uint8_t SYSEX_START = 0xF0;
constexpr std::uint8_t SYSEX_END = 0xF7;
constexpr std::uint8_t OBERHEIM_ID = 0x10;
constexpr std::uint8_t DEVICE_COMMON = 0x02;			// every message, except:
constexpr std::uint8_t DEVICE_MATRIX12_MULTI = 0x04;	// multi patch dump of the Matrix-12
constexpr std::uint8_t COMMAND_PROGRAM_DUMP = 0x01;
constexpr std::uint8_t TYPE_SINGLE = 0x00;
constexpr std::uint8_t TYPE_MULTI = 0x01;

constexpr std::size_t DUMP_HEADER_LENGTH = 6;	// F0 10 <device> 01 <type> <program>

constexpr std::size_t SINGLE_VALUE_COUNT = 196;
constexpr std::size_t XPANDER_MULTI_VALUE_COUNT = 58;
constexpr std::size_t MATRIX12_MULTI_VALUE_COUNT = 106;	// ASSUMED

// Length of a whole dump, F0 and F7 included
constexpr std::size_t dumpLength(std::size_t valueCount) {
	return DUMP_HEADER_LENGTH + 2 * valueCount + 1;
}
static_assert(dumpLength(SINGLE_VALUE_COUNT) == 399, "single patch");
static_assert(dumpLength(XPANDER_MULTI_VALUE_COUNT) == 123, "multi patch, Xpander");
static_assert(dumpLength(MATRIX12_MULTI_VALUE_COUNT) == 219, "multi patch, Matrix-12 (assumed)");

//============================================================================
// VALUE NAMES
//============================================================================
// Codes: the index in the table is the value in the dump.

constexpr std::array<const char*, 15> FILTER_MODES{
	"1 POLE LOW", "2 POLE LOW", "3 POLE LOW", "4 POLE LOW",
	"1 POLE HIGH", "2 POLE HIGH", "3 POLE HIGH",
	"2 POLE BAND", "4 POLE BAND",
	"2 POLE NOTCH",
	"3 POLE PHASE",
	"2 HIGH + 1 LOW", "3 HIGH + 1 LOW",
	"2 NOTCH + 1 LOW",
	"3 PHASE + 1 LOW"};

constexpr std::array<const char*, 2> FM_DESTINATIONS{"VCO1", "VCF"};

constexpr std::array<const char*, 27> MODULATION_SOURCES{
	"KBD", "LAG", "VEL", "RVEL", "PRES",
	"TRK1", "TRK2", "TRK3",
	"RMP1", "RMP2", "RMP3", "RMP4",
	"ENV1", "ENV2", "ENV3", "ENV4", "ENV5",
	"PED1", "PED2",
	"LFO1", "LFO2", "LFO3", "LFO4", "LFO5",
	"VIB", "LEV1", "LEV2"};

constexpr std::array<const char*, 47> MODULATION_DESTINATIONS{
	"VCO1_FRQ", "VCO1_PW", "VCO1_VOL",
	"VCO2_FRQ", "VCO2_PW", "VCO2_VOL",
	"VCF_FRQ", "VCF_RES", "VCA1_VOL", "VCA2_VOL",
	"LFO1_SPD", "LFO1_AMP",
	"LFO2_SPD", "LFO2_AMP",
	"LFO3_SPD", "LFO3_AMP",
	"LFO4_SPD", "LFO4_AMP",
	"LFO5_SPD", "LFO5_AMP",
	"ENV1_DLY", "ENV1_ATK", "ENV1_DCY", "ENV1_REL", "ENV1_AMP",
	"ENV2_DLY", "ENV2_ATK", "ENV2_DCY", "ENV2_REL", "ENV2_AMP",
	"ENV3_DLY", "ENV3_ATK", "ENV3_DCY", "ENV3_REL", "ENV3_AMP",
	"ENV4_DLY", "ENV4_ATK", "ENV4_DCY", "ENV4_REL", "ENV4_AMP",
	"ENV5_DLY", "ENV5_ATK", "ENV5_DCY", "ENV5_REL", "ENV5_AMP",
	"FM_AMP", "LAG_SPD"};

constexpr std::array<const char*, 4> LFO_RETRIGGER_MODES{"OFF", "SINGLE", "MULTI", "EXTRIG"};

// The vibrato of the multi patches has the same waves, without SAMPLE
constexpr std::array<const char*, 7> LFO_WAVES{
	"TRIANGLE", "UP SAW", "DOWN SAW", "SQUARE", "RANDOM", "NOISE", "SAMPLE"};
constexpr std::array<const char*, 6> VIBRATO_WAVES{
	"TRIANGLE", "UP SAW", "DOWN SAW", "SQUARE", "RANDOM", "NOISE"};

constexpr std::array<const char*, 6> LFO_TRIGGER_SOURCES{"LFO1", "LFO2", "LFO3", "LFO4", "LFO5", "VIB"};

constexpr std::array<const char*, 3> VIBRATO_SOURCES{"OFF", "LEV2", "PED2"};

constexpr std::array<const char*, 6> ZONE_MODES{
	"ROTATE", "REASSIGN", "RESET", "UNI-LOW", "UNI-HIGH", "UNI-LAST"};

// The eighth position takes the voice out of the stereo mix:
// "DIR", its own output, on the Xpander; "OFF" on the Matrix-12
constexpr std::array<const char*, 8> PAN_POSITIONS{
	"LEFT", "LF2", "LF1", "MID", "RT1", "RT2", "RIGHT", "DIR"};
constexpr int PAN_OUT_OF_MIX = 7;

// Bit fields
struct Flag {
	int mask;
	const char* name;
};
constexpr std::array<Flag, 4> FIXED_MODULATION_FLAGS{{
	{0x01, "KEYBD"}, {0x02, "LAG"}, {0x04, "LEV1"}, {0x08, "VIB"}}};
constexpr std::array<Flag, 5> VCO_WAVE_FLAGS{{
	{0x01, "TRI"}, {0x02, "SAW"}, {0x04, "PULSE"}, {0x08, "SYNC"}, {0x10, "NOISE"}}};

constexpr int LAG_LEGATO = 0x01;
constexpr int LAG_EXPO = 0x02;			// LINEAR if not EXPO
constexpr int LAG_EQUAL_TIME = 0x04;

constexpr int ENVELOPE_RESET = 0x01;	// 0x02 is not used
constexpr int ENVELOPE_MULTI = 0x04;	// SINGLE if not MULTI
constexpr int ENVELOPE_GATED = 0x08;
constexpr int ENVELOPE_EXTRIG = 0x10;
constexpr int ENVELOPE_LFOTRIG = 0x20;
constexpr int ENVELOPE_DADR = 0x40;
constexpr int ENVELOPE_FREERUN = 0x80;

constexpr int RAMP_GATED = 0x01;
constexpr int RAMP_LFOTRIG = 0x02;
constexpr int RAMP_EXTRIG = 0x04;
constexpr int RAMP_MULTI = 0x08;		// SINGLE if not MULTI

// Limits of the values
struct Range {
	int low;
	int high;
	constexpr bool contains(int value) const { return value >= low && value <= high; }
};
constexpr Range TRANSPOSE_RANGE{-36, 24};	// semitones
constexpr Range DETUNE_RANGE{-31, 31};		// Matrix-12 only
constexpr Range LEVEL_RANGE{0, 63};			// volume, vibrato speed, amplitude and amounts
constexpr Range SWITCH_RANGE{0, 1};
constexpr Range NOTE_RANGE{0, 127};
constexpr Range PROGRAM_RANGE{0, 99};
constexpr Range ZONE_INPUT_RANGE{0, 16};	// MIDI channels 1 to 16, then OMNI
constexpr int ZONE_INPUT_OMNI = 16;
constexpr Range NAME_RANGE{32, 95};			// ASCII, space to underscore
constexpr std::size_t NAME_LENGTH = 8;

//============================================================================
// SINGLE PATCH (the same dump for the Xpander and the Matrix-12)
//============================================================================

struct Vco { int freq, detune, pulseWidth, volume, fixedModulations, waves; };
struct Vcf { int freq, resonance, mode, vca1, vca2, fixedModulations; };
struct FmLag { int fmAmp, fmDestination, lagInput, lagRate, lagMode; };
struct Lfo { int speed, retriggerMode, lag, wave, retriggerPoint, sampledSource, amp; };
struct Envelope { int flags, triggerLfo, delay, attack, decay, sustain, release, amp; };
struct Track { int input; std::array<int, 5> points; };
struct Ramp { int rate, flags, triggerLfo; };

struct Modulation {
	int source;
	int amount;			// -63 to +63
	bool isQuantized;
	int destination;

	// Entries that are not used hold codes out of range
	bool isUsed() const {
		return source < static_cast<int>(MODULATION_SOURCES.size())
			&& destination < static_cast<int>(MODULATION_DESTINATIONS.size());
	}
};

struct SinglePatch {
	int program = 0;
	std::array<Vco, 2> vcos{};
	Vcf vcf{};
	FmLag fmLag{};
	std::array<Lfo, 5> lfos{};
	std::array<Envelope, 5> envelopes{};
	std::array<Track, 3> tracks{};
	std::array<Ramp, 4> ramps{};
	std::array<Modulation, 20> modulations{};
	std::string name;	// as received: may hold characters that cannot be displayed
	std::vector<std::string> problems;	// codes that mean nothing
};

//============================================================================
// MULTI PATCH
//============================================================================

enum class Synth { Xpander, Matrix12 };

struct MultiVoice {
	int transpose = 0;
	int volume = 0;
	int pan = 0;
	int source = 0;	// see describeSource()
	std::optional<int> detune;		// Matrix-12 only: the Xpander has none
	std::optional<int> singlePatch;	// not known for the Matrix-12: absent from its assumed layout
};

struct MultiZone {
	int input = 0;	// 0 to 15: MIDI channels 1 to 16; 16: OMNI
	int low = 0;	// MIDI notes
	int high = 0;
	int mode = 0;
	std::optional<int> options;	// Matrix-12 only, order of the bits not known
};

struct Vibrato {
	int speed = 0, lag = 0, wave = 0, amp = 0;
	int speedSource = 0, ampSource = 0;
	int speedAmount = 0, ampAmount = 0;
};

struct MultiPatch {
	Synth synth = Synth::Xpander;
	int program = 0;
	std::vector<MultiVoice> voices;	// 6, or 12 for the Matrix-12
	std::vector<MultiZone> zones;	// 3, or 6 for the Matrix-12
	Vibrato vibrato;
	std::string name;
	std::vector<std::string> problems;	// values that no setting gives

	bool isValid() const { return problems.empty(); }
};

// What plays a voice
struct VoiceSource {
	enum class Kind { Zone, ControlVoltage, MidiChannel, Invalid };
	Kind kind;
	int number;	// from 1; the value itself when it is invalid
};
// Xpander: 0-2 zones 1-3, 3-8 CV 1-6, 9-24 MIDI channels 1-16
// Matrix-12 (assumed): 0-5 zones 1-6, 6-21 MIDI channels 1-16
VoiceSource describeSource(Synth synth, int source);

//============================================================================
// DECODING
//============================================================================

// A patch dump that was not decoded: its size is not the expected one
struct UndecodedDump {
	std::size_t offset;			// place in the file
	std::string description;
	std::vector<int> values;	// two bytes each
};

// What a file holds
struct SysExFile {
	std::size_t size = 0;
	std::size_t messageCount = 0;		// complete or not
	std::vector<SinglePatch> singles;	// in the order of the file
	std::vector<MultiPatch> multis;
	std::vector<UndecodedDump> undecoded;
	std::vector<std::string> truncated;	// messages that stop before their end
	std::size_t otherOberheimMessages = 0;
	std::size_t foreignMessages = 0;	// other makers
	std::size_t strayBytes = 0;			// outside of any system exclusive message
	std::size_t missingEnds = 0;		// dumps decoded although their F7 is missing

	// The last dump of this number, as the memory of a synthesizer would keep it;
	// nullptr if there is none
	const SinglePatch* findSingle(int program) const;
};

// Two bytes (bits 0 to 6, then bit 7) to one value. The other bits are ignored.
constexpr int unpack(std::uint8_t low, std::uint8_t high) {
	return (low & 0x7F) | ((high & 0x01) << 7);
}

// Any content is accepted: what is not a patch dump is counted and skipped.
SysExFile decodeFile(const Bytes& bytes);

}	// namespace xpander

#endif	// XPANDER_SYSEX_H
