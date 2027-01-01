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
// What a multi patch means for a player (who plays what, splits and layers) and
// how the patches of a file refer to each other. Nothing here displays anything.
//============================================================================

#ifndef PATCH_ANALYSIS_H
#define PATCH_ANALYSIS_H

#include "XpanderSysEx.h"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace xpander {

// Voices played together by one source: a zone, a MIDI channel or a CV input
struct Part {
	VoiceSource source;
	int channel;			// 1 to 16, ALL_CHANNELS, or NO_CHANNEL for a CV input
	int low;				// MIDI notes
	int high;
	std::vector<int> voices;	// from 1

	static constexpr int ALL_CHANNELS = 0;
	static constexpr int NO_CHANNEL = -1;
};

// The parts of a multi patch, zones first. Zones without voice and voices
// whose source is invalid are left out.
std::vector<Part> findParts(const MultiPatch& multi);

// Zones, from 1, that no voice uses
std::vector<int> findSilentZones(const MultiPatch& multi);

// Two parts that can be played from the same MIDI channel
struct Relation {
	std::size_t first;	// places in the result of findParts()
	std::size_t second;
	bool isLayer;		// some notes play both; else a split of the keyboard
	int low;			// notes played by both, for a layer
	int high;
};
std::vector<Relation> findRelations(const std::vector<Part>& parts);

// Which single patches are used by which multi patches. Only the multi patches
// that are valid count: the others hold numbers that mean nothing.
struct SingleUses {
	std::map<int, std::set<int>> multisBySingle;	// program numbers
	std::set<int> missing;	// used, but not in the file
	std::set<int> unused;	// in the file, but not used
};
SingleUses findSingleUses(const SysExFile& file);

// "60 (C4)", middle C being C4
std::string describeNote(int note);

// "00-12 15 20-99", each number preceded by the prefix
std::string describeNumbers(const std::set<int>& numbers, const std::string& prefix);

}	// namespace xpander

#endif	// PATCH_ANALYSIS_H
