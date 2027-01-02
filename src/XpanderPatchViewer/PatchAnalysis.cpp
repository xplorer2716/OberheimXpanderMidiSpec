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
// What a multi patch means: see PatchAnalysis.h
//
// Implements FTR-ANA-001
//============================================================================

#include "PatchAnalysis.h"

// RQ-ANA-001, DEC-ANA-001
std::vector<Part> findParts(const MultiPatch& multi) {
	// In the dump, the sources are numbered in the order that we want: zones, CV
	// inputs, MIDI channels. So try each number, and collect the voices that have it.
	// 24 is the highest number, MIDI channel 16 on the Xpander.
	std::vector<Part> parts;
	for (int value = 0; value <= 24; value++) {
		Part part;
		part.source.kind = SourceKind::Invalid;
		part.source.number = value;
		int voiceNumber = 1;
		for (const MultiVoice& voice : multi.voices) {
			if (voice.sourceValue == value) {
				part.source = voice.source;
				part.voices.push_back(voiceNumber);
			}
			voiceNumber++;
		}
		if (part.source.kind == SourceKind::Invalid) {
			continue;	// no voice has this source, or it means nothing
		}

		// Which notes play this part?
		part.channel = NO_CHANNEL;
		part.lowNote = 0;
		part.highNote = NOTE_MAX;
		if (part.source.kind == SourceKind::MidiChannel) {
			part.channel = part.source.number;
		}
		if (part.source.kind == SourceKind::Zone) {
			const MultiZone& zone = multi.zones[part.source.number - 1];
			part.channel = zone.input + 1;
			if (zone.input == ZONE_INPUT_OMNI) {
				part.channel = ALL_CHANNELS;
			}
			part.lowNote = zone.lowNote;
			part.highNote = zone.highNote;
		}
		parts.push_back(part);
	}
	return parts;
}

// True if one MIDI channel can play both parts
// RQ-ANA-002
static bool shareChannel(const Part& first, const Part& second) {
	if (first.channel == NO_CHANNEL || second.channel == NO_CHANNEL) {
		return false;
	}
	if (first.channel == ALL_CHANNELS || second.channel == ALL_CHANNELS) {
		return true;
	}
	return first.channel == second.channel;
}

// RQ-ANA-002, DEC-ANA-001
std::vector<Relation> findRelations(const std::vector<Part>& parts) {
	std::vector<Relation> relations;
	const int partCount = static_cast<int>(parts.size());
	for (int i = 0; i < partCount; i++) {
		for (int j = i + 1; j < partCount; j++) {
			if (!shareChannel(parts[i], parts[j])) {
				continue;
			}
			// The notes that are in both parts: from the higher of the two low limits
			// to the lower of the two high limits. If they cross, there is none.
			Relation relation;
			relation.firstPart = i;
			relation.secondPart = j;
			relation.lowNote = parts[i].lowNote;
			if (parts[j].lowNote > relation.lowNote) {
				relation.lowNote = parts[j].lowNote;
			}
			relation.highNote = parts[i].highNote;
			if (parts[j].highNote < relation.highNote) {
				relation.highNote = parts[j].highNote;
			}
			relation.isLayer = relation.lowNote <= relation.highNote;
			relations.push_back(relation);
		}
	}
	return relations;
}

// True if at least one voice of the multi patch uses this single patch
// RQ-ANA-003
static bool usesSingle(const MultiPatch& multi, int singleProgram) {
	for (const MultiVoice& voice : multi.voices) {
		if (voice.singlePatch == singleProgram) {
			return true;
		}
	}
	return false;
}

// RQ-ANA-003, DEC-ANA-001
std::vector<int> findMultisUsing(const SysExFile& file, int singleProgram) {
	std::vector<int> programs;
	for (const MultiPatch& multi : file.multis) {
		if (multi.problems.empty() && usesSingle(multi, singleProgram)) {
			programs.push_back(multi.program);
		}
	}
	return programs;
}
