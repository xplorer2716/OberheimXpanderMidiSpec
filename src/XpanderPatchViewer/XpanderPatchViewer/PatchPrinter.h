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
// Display of the decoded patches: plain ASCII, 100 columns at most, with or
// without colours.
//============================================================================

#ifndef PATCH_PRINTER_H
#define PATCH_PRINTER_H

#include "PatchAnalysis.h"
#include "XpanderSysEx.h"

#include <iosfwd>
#include <string>

namespace xpander {

class PatchPrinter {
public:
	static constexpr std::size_t WIDTH = 100;

	PatchPrinter(std::ostream& out, const SysExFile& file, bool useColours);

	// Every patch of the file, one line or less each
	void printList();

	// What the file holds, and how its patches refer to each other
	void printSynthesis();

	// Everything about one patch
	void printSingle(const SinglePatch& patch);
	void printMulti(const MultiPatch& multi);

	// The values of the dumps whose size is not the expected one
	void printUndecoded();

private:
	enum class Style { Title, Header, Warning, Dim };
	std::string styled(Style style, const std::string& text) const;

	void printTitle(const std::string& text);
	void printHeader(const std::string& text);
	void printWarning(const std::string& text);
	// "label   text", the text being cut into lines of the right width
	void printField(const std::string& label, const std::string& text);

	std::string describeSingleOf(const MultiVoice& voice) const;

	void printSingleList();
	void printMultiList();
	void printVcos(const SinglePatch& patch);
	void printLfos(const SinglePatch& patch);
	void printEnvelopes(const SinglePatch& patch);
	void printTracksAndRamps(const SinglePatch& patch);
	void printModulations(const SinglePatch& patch);
	void printVoices(const MultiPatch& multi);
	void printVibrato(const Vibrato& vibrato);
	void printZones(const MultiPatch& multi);
	void printMultiSynthesis(const MultiPatch& multi);
	void printMultiCounts();
	void printSingleUses();
	void printOtherMessages();

	std::ostream& _out;
	const SysExFile& _file;
	bool _useColours;
};

}	// namespace xpander

#endif	// PATCH_PRINTER_H
