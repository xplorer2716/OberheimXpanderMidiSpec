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
// WHAT A MULTI PATCH MEANS
//
// Once a multi patch is decoded, some questions remain for a musician: which
// voices play together, on which notes, and which single patches are used.
// These functions answer them. They do not display anything.
//============================================================================

#ifndef PATCH_ANALYSIS_H
#define PATCH_ANALYSIS_H

#include "XpanderSysEx.h"

#include <string>
#include <vector>

// Voices that are played by the same source: a zone, a CV input or a MIDI channel
struct Part {
	VoiceSource source;
	int channel;				// MIDI channel 1 to 16, or one of the two below
	int lowNote;
	int highNote;
	std::vector<int> voices;	// numbers of the voices, from 1
};
const int ALL_CHANNELS = 0;		// a zone whose input is OMNI
const int NO_CHANNEL = -1;		// a CV input

// The parts of a multi patch: zones first, then CV inputs, then MIDI channels.
// A source without voice makes no part.
std::vector<Part> findParts(const MultiPatch& multi);

// Two parts that listen to the same MIDI channel. If some notes play both, it is
// a layer. Else it is a split: each part has its own notes.
struct Relation {
	int firstPart;	// places in the list of the parts, from 0
	int secondPart;
	bool isLayer;
	int lowNote;	// for a layer, the notes that play both parts
	int highNote;
};
std::vector<Relation> findRelations(const std::vector<Part>& parts);

// The numbers of the multi patches that use this single patch. The multi patches
// with problems are left out: their numbers cannot be trusted.
std::vector<int> findMultisUsing(const SysExFile& file, int singleProgram);

#endif	// PATCH_ANALYSIS_H
