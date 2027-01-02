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
// DISPLAY OF THE PATCHES
//
// Plain text, 100 columns at most. Nothing here knows the MIDI protocol: if you
// only want to understand the dumps, you can skip this file.
//============================================================================

#ifndef PATCH_PRINTER_H
#define PATCH_PRINTER_H

#include "XpanderSysEx.h"

#include <cstdio>

const int DISPLAY_WIDTH = 100;

// Where to write, and how
struct Output {
	std::FILE* file;	// stdout, or a file opened for writing
	bool useColours;	// only for a console that understands them
};

// All the patches of the file, in short
void printList(const Output& output, const SysExFile& file);

// One patch in full. A multi patch needs the file to name its single patches.
void printSingle(const Output& output, const SinglePatch& patch);
void printMulti(const Output& output, const MultiPatch& multi, const SysExFile& file);

// The values of the dumps that could not be decoded
void printUndecoded(const Output& output, const SysExFile& file);

// What the file holds, which single patches are used, what was skipped
void printSynthesis(const Output& output, const SysExFile& file);

#endif	// PATCH_PRINTER_H
