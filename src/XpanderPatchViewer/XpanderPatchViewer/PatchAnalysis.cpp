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

#include "PatchAnalysis.h"

#include <algorithm>

namespace xpander {

namespace {

// Zones first, then CV inputs, then MIDI channels: the order of the values
bool isSameSource(const VoiceSource& a, const VoiceSource& b) {
	return a.kind == b.kind && a.number == b.number;
}

Part makePart(const MultiPatch& multi, const VoiceSource& source) {
	Part part{source, Part::NO_CHANNEL, NOTE_RANGE.low, NOTE_RANGE.high, {}};
	if (source.kind == VoiceSource::Kind::MidiChannel) {
		part.channel = source.number;
	}
	else if (source.kind == VoiceSource::Kind::Zone) {
		const MultiZone& zone = multi.zones[static_cast<std::size_t>(source.number - 1)];
		part.channel = zone.input == ZONE_INPUT_OMNI ? Part::ALL_CHANNELS : zone.input + 1;
		part.low = zone.low;
		part.high = zone.high;
	}
	return part;
}

bool shareChannel(const Part& a, const Part& b) {
	if (a.channel == Part::NO_CHANNEL || b.channel == Part::NO_CHANNEL) {
		return false;
	}
	return a.channel == b.channel || a.channel == Part::ALL_CHANNELS || b.channel == Part::ALL_CHANNELS;
}

}	// namespace

std::vector<Part> findParts(const MultiPatch& multi) {
	std::vector<Part> parts;
	for (std::size_t i = 0; i < multi.voices.size(); ++i) {
		const VoiceSource source = describeSource(multi.synth, multi.voices[i].source);
		if (source.kind == VoiceSource::Kind::Invalid) {
			continue;
		}
		auto part = std::find_if(parts.begin(), parts.end(),
			[&source](const Part& other) { return isSameSource(other.source, source); });
		if (part == parts.end()) {
			part = parts.insert(parts.end(), makePart(multi, source));
		}
		part->voices.push_back(static_cast<int>(i) + 1);
	}
	std::stable_sort(parts.begin(), parts.end(), [](const Part& a, const Part& b) {
		return a.source.kind != b.source.kind ? a.source.kind < b.source.kind : a.source.number < b.source.number;
	});
	return parts;
}

std::vector<int> findSilentZones(const MultiPatch& multi) {
	std::vector<int> silentZones;
	for (int zone = 1; zone <= static_cast<int>(multi.zones.size()); ++zone) {
		const bool hasVoice = std::any_of(multi.voices.begin(), multi.voices.end(), [&](const MultiVoice& voice) {
			return isSameSource(describeSource(multi.synth, voice.source), {VoiceSource::Kind::Zone, zone});
		});
		if (!hasVoice) {
			silentZones.push_back(zone);
		}
	}
	return silentZones;
}

std::vector<Relation> findRelations(const std::vector<Part>& parts) {
	std::vector<Relation> relations;
	for (std::size_t i = 0; i < parts.size(); ++i) {
		for (std::size_t j = i + 1; j < parts.size(); ++j) {
			if (shareChannel(parts[i], parts[j])) {
				const int low = std::max(parts[i].low, parts[j].low);
				const int high = std::min(parts[i].high, parts[j].high);
				relations.push_back({i, j, low <= high, low, high});
			}
		}
	}
	return relations;
}

SingleUses findSingleUses(const SysExFile& file) {
	SingleUses uses;
	for (const MultiPatch& multi : file.multis) {
		if (!multi.isValid()) {
			continue;
		}
		for (const MultiVoice& voice : multi.voices) {
			if (voice.singlePatch) {
				uses.multisBySingle[*voice.singlePatch].insert(multi.program);
			}
		}
	}
	for (const auto& [single, multis] : uses.multisBySingle) {
		if (file.findSingle(single) == nullptr) {
			uses.missing.insert(single);
		}
	}
	for (const SinglePatch& single : file.singles) {
		if (uses.multisBySingle.count(single.program) == 0) {
			uses.unused.insert(single.program);
		}
	}
	return uses;
}

std::string describeNote(int note) {
	static const char* const NAMES[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
	constexpr int NOTES_PER_OCTAVE = 12;
	if (!NOTE_RANGE.contains(note)) {
		return std::to_string(note) + " (?)";
	}
	return std::to_string(note) + " (" + NAMES[note % NOTES_PER_OCTAVE]
		+ std::to_string(note / NOTES_PER_OCTAVE - 1) + ")";
}

std::string describeNumbers(const std::set<int>& numbers, const std::string& prefix) {
	const auto describe = [&prefix](int number) {
		return prefix + (number < 10 ? "0" : "") + std::to_string(number);
	};
	std::string text;
	for (auto it = numbers.begin(); it != numbers.end();) {
		const int first = *it;
		int last = first;
		while (++it != numbers.end() && *it == last + 1) {
			last = *it;
		}
		text += (text.empty() ? "" : " ") + describe(first);
		if (last > first) {
			text += (last == first + 1 ? " " : "-") + describe(last);
		}
	}
	return text;
}

}	// namespace xpander
