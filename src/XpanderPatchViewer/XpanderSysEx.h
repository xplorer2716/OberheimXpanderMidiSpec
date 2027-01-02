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
// THE PATCH DUMPS OF THE OBERHEIM XPANDER AND MATRIX-12
//
// Start here. This file describes what a patch holds. XpanderSysEx.cpp, to
// read next, turns the bytes of a .syx file into these structures.
// The other files only use the result: PatchAnalysis (what a multi patch
// means), PatchPrinter (display), HtmlExport (web page), XpanderPatchViewer
// (command line).
//
// The README.md of the repository gives the same format as tables:
// https://github.com/xplorer2716/OberheimXpanderMidiSpec
//
// Two words to know:
// - a SINGLE patch is one sound (oscillators, filter, envelopes...);
// - a MULTI patch gives a single patch to each voice, and says which notes play
//   which voice. It holds the numbers of the single patches, not their sound.
//
// CURRENT VERSION IS: 2.2
// 2.2
// - option --clean: a copy of the file with the patches only
// 2.1
// - Matrix-12 multi patches: the ASSUMED layout has 118 values instead of 106,
//   with the single patch of each voice, as in one file of unknown origin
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

#include <cstddef>
#include <string>
#include <vector>

//============================================================================
// SIZE OF THE DUMPS
//============================================================================
// A dump is: F0 10 <device> 01 <type> <program> <data> F7
// That is 6 bytes, then 2 bytes for each value, then 1 byte.

const int SINGLE_VALUE_COUNT = 196;			// 399 bytes in all
const int XPANDER_MULTI_VALUE_COUNT = 58;	// 123 bytes in all
const int MATRIX12_MULTI_VALUE_COUNT = 118;	// 243 bytes in all, ASSUMED

//============================================================================
// NAMES OF THE VALUES
//============================================================================
// Many values are codes. The place in the list, from 0, is the code: a filter
// mode of 3 is "4 POLE LOW". A dump may hold a code that is not in the list:
// always use nameOf(), which checks it.

const std::vector<std::string> FILTER_MODES = {
	"1 POLE LOW", "2 POLE LOW", "3 POLE LOW", "4 POLE LOW",
	"1 POLE HIGH", "2 POLE HIGH", "3 POLE HIGH",
	"2 POLE BAND", "4 POLE BAND",
	"2 POLE NOTCH",
	"3 POLE PHASE",
	"2 HIGH + 1 LOW", "3 HIGH + 1 LOW",
	"2 NOTCH + 1 LOW",
	"3 PHASE + 1 LOW"};

const std::vector<std::string> FM_DESTINATIONS = {"VCO1", "VCF"};

const std::vector<std::string> MODULATION_SOURCES = {
	"KBD", "LAG", "VEL", "RVEL", "PRES",
	"TRK1", "TRK2", "TRK3",
	"RMP1", "RMP2", "RMP3", "RMP4",
	"ENV1", "ENV2", "ENV3", "ENV4", "ENV5",
	"PED1", "PED2",
	"LFO1", "LFO2", "LFO3", "LFO4", "LFO5",
	"VIB", "LEV1", "LEV2"};

const std::vector<std::string> MODULATION_DESTINATIONS = {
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

const std::vector<std::string> LFO_RETRIGGER_MODES = {"OFF", "SINGLE", "MULTI", "EXTRIG"};

const std::vector<std::string> LFO_WAVES = {
	"TRIANGLE", "UP SAW", "DOWN SAW", "SQUARE", "RANDOM", "NOISE", "SAMPLE"};
const int LFO_WAVE_SAMPLE = 6;

// The LFO that triggers an envelope or a ramp
const std::vector<std::string> TRIGGER_LFOS = {"LFO1", "LFO2", "LFO3", "LFO4", "LFO5", "VIB"};

// The vibrato belongs to the multi patch. It is an LFO without the SAMPLE wave.
const std::vector<std::string> VIBRATO_WAVES = {
	"TRIANGLE", "UP SAW", "DOWN SAW", "SQUARE", "RANDOM", "NOISE"};
const std::vector<std::string> VIBRATO_SOURCES = {"OFF", "LEV2", "PED2"};

const std::vector<std::string> ZONE_MODES = {
	"ROTATE", "REASSIGN", "RESET", "UNI-LOW", "UNI-HIGH", "UNI-LAST"};

// Positions from left to right. The last one takes the voice out of the stereo
// mix: it is called DIR on the Xpander and OFF on the Matrix-12.
const std::vector<std::string> PAN_POSITIONS = {
	"LEFT", "LF2", "LF1", "MID", "RT1", "RT2", "RIGHT", "DIR"};
const int PAN_OUT_OF_MIX = 7;

// The name of a code, or "?31" if the code 31 is not in the list
std::string nameOf(const std::vector<std::string>& names, int code);

//============================================================================
// BIT FIELDS
//============================================================================
// Some values hold several switches, one in each bit.

// What moves the frequency of an oscillator or of the filter
const int FOLLOW_KEYBOARD = 0x01;
const int FOLLOW_LAG = 0x02;
const int FOLLOW_LEVER1 = 0x04;
const int FOLLOW_VIBRATO = 0x08;

const int VCO_TRIANGLE = 0x01;
const int VCO_SAW = 0x02;
const int VCO_PULSE = 0x04;
const int VCO_SYNC = 0x08;
const int VCO_NOISE = 0x10;

const int LAG_LEGATO = 0x01;
const int LAG_EXPO = 0x02;			// if not set: LINEAR
const int LAG_EQUAL_TIME = 0x04;

const int ENVELOPE_RESET = 0x01;	// 0x02 is not used
const int ENVELOPE_MULTI = 0x04;	// if not set: SINGLE
const int ENVELOPE_GATED = 0x08;
const int ENVELOPE_EXTRIG = 0x10;
const int ENVELOPE_LFOTRIG = 0x20;
const int ENVELOPE_DADR = 0x40;
const int ENVELOPE_FREERUN = 0x80;

const int RAMP_GATED = 0x01;
const int RAMP_LFOTRIG = 0x02;
const int RAMP_EXTRIG = 0x04;
const int RAMP_MULTI = 0x08;		// if not set: SINGLE

//============================================================================
// SINGLE PATCH
//============================================================================
// The Xpander and the Matrix-12 send the same dump for a single patch. Nothing
// in it tells which of the two sent it.

const int VCO_COUNT = 2;
const int LFO_COUNT = 5;
const int ENVELOPE_COUNT = 5;
const int TRACK_COUNT = 3;
const int TRACK_POINT_COUNT = 5;
const int RAMP_COUNT = 4;
const int MODULATION_COUNT = 20;

struct Vco {
	int frequency;	// semitones
	int detune;		// -31 to +31
	int pulseWidth;
	int volume;
	int follows;	// bits FOLLOW_...
	int waves;		// bits VCO_...
};

struct Vcf {
	int frequency;
	int resonance;
	int mode;		// FILTER_MODES
	int vca1;
	int vca2;
	int follows;	// bits FOLLOW_...
};

struct FmLag {
	int fmAmplitude;
	int fmDestination;	// FM_DESTINATIONS
	int lagInput;		// MODULATION_SOURCES
	int lagRate;
	int lagMode;		// bits LAG_...
};

struct Lfo {
	int speed;
	int retriggerMode;	// LFO_RETRIGGER_MODES
	int lag;			// 1 if on
	int wave;			// LFO_WAVES
	int retriggerPoint;
	int sampledSource;	// MODULATION_SOURCES, used by the SAMPLE wave only
	int amplitude;
};

struct Envelope {
	int flags;			// bits ENVELOPE_...
	int triggerLfo;		// TRIGGER_LFOS, used if ENVELOPE_LFOTRIG is set
	int delay;
	int attack;
	int decay;
	int sustain;
	int release;
	int amplitude;
};

struct Track {
	int input;			// MODULATION_SOURCES
	int points[TRACK_POINT_COUNT];
};

struct Ramp {
	int rate;
	int flags;			// bits RAMP_...
	int triggerLfo;		// TRIGGER_LFOS, used if RAMP_LFOTRIG is set
};

struct Modulation {
	bool isUsed;		// if false, the other values mean nothing
	int source;			// MODULATION_SOURCES
	int amount;			// -63 to +63
	bool isQuantized;
	int destination;	// MODULATION_DESTINATIONS
};

struct SinglePatch {
	int program;		// 0 to 99
	std::string name;	// 8 characters, as received: any byte is possible
	Vco vcos[VCO_COUNT];
	Vcf vcf;
	FmLag fmLag;
	Lfo lfos[LFO_COUNT];
	Envelope envelopes[ENVELOPE_COUNT];
	Track tracks[TRACK_COUNT];
	Ramp ramps[RAMP_COUNT];
	Modulation modulations[MODULATION_COUNT];

	// The values that mean nothing, as text. Empty for a healthy patch.
	std::vector<std::string> problems;
};

//============================================================================
// MULTI PATCH
//============================================================================

enum class Synth { Xpander, Matrix12 };

const int TRANSPOSE_MIN = -36;	// semitones
const int TRANSPOSE_MAX = 24;
const int DETUNE_MIN = -31;
const int DETUNE_MAX = 31;
const int LEVEL_MAX = 63;		// volume, speed, amplitude, amount
const int NOTE_MAX = 127;
const int PROGRAM_MAX = 99;
const int ZONE_INPUT_OMNI = 16;	// 0 to 15 are the MIDI channels 1 to 16

// What plays a voice: a zone, a control voltage input (Xpander only), or
// directly a MIDI channel
enum class SourceKind { Zone, ControlVoltage, MidiChannel, Invalid };
struct VoiceSource {
	SourceKind kind;
	int number;	// from 1. If the kind is Invalid: the value found in the dump
};

struct MultiVoice {
	int transpose;
	int volume;
	int pan;			// PAN_POSITIONS
	int detune;			// Matrix-12 only: 0 for the Xpander, which has none
	int sourceValue;	// as in the dump
	VoiceSource source;	// what this value means
	int singlePatch;	// 0 to 99
};

// A zone plays its voices with the notes of one MIDI channel, or of all of
// them (OMNI), between two limits
struct MultiZone {
	int input;		// 0 to 15: MIDI channels 1 to 16; 16: OMNI
	int lowNote;
	int highNote;
	int mode;		// ZONE_MODES
	int options;	// Matrix-12 only. Switches whose order is not known
};

struct Vibrato {
	int speed;
	int lag;				// 1 if on
	int wave;				// VIBRATO_WAVES
	int amplitude;
	int speedSource;		// VIBRATO_SOURCES: what moves the speed
	int amplitudeSource;
	int speedAmount;		// how much
	int amplitudeAmount;
};

struct MultiPatch {
	Synth synth;
	int program;
	std::string name;				// 8 characters, as received
	std::vector<MultiVoice> voices;	// 6, or 12 for a Matrix-12
	std::vector<MultiZone> zones;	// 3, or 6 for a Matrix-12
	Vibrato vibrato;

	// The values that the synthesizer never sets, as text. A multi patch that was
	// never programmed has many of them. Empty for a healthy patch.
	std::vector<std::string> problems;
};

//============================================================================
// CONTENT OF A FILE
//============================================================================

// A patch dump that could not be decoded because its size is not the known one
struct UndecodedDump {
	std::string description;
	std::vector<int> values;
};

struct SysExFile {
	int byteCount = 0;
	int messageCount = 0;				// all the messages, complete or not
	std::vector<SinglePatch> singles;	// in the order of the file
	std::vector<MultiPatch> multis;
	std::vector<UndecodedDump> undecoded;

	// The dumps of "singles" and "multis" as they were received, one after the
	// other, in the order of the file: a .syx file with the patches only
	std::vector<unsigned char> patchDumps;

	std::vector<std::string> truncated;	// messages cut before their end, as text
	int missingEndCount = 0;			// patches decoded although their F7 is missing
	int otherOberheimCount = 0;			// Oberheim messages that are not patches
	int otherMakerCount = 0;
	int strayByteCount = 0;				// bytes outside of any message
};

// Decodes the whole content of a file. Any content is accepted.
SysExFile decodeFile(const std::vector<unsigned char>& bytes);

// The single patch with this number, or nullptr if it is not in the file.
// If the file has several, the last one: it is the one that a synthesizer
// would keep after receiving the file.
const SinglePatch* findSingle(const SysExFile& file, int program);

#endif	// XPANDER_SYSEX_H
