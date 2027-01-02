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
// THE PROGRAM: shows the patches of a .syx file in a console
//
// main() is at the end: it reads the options, loads the file, decodes it, then
// displays it. To learn the format of the patches, start with XpanderSysEx.h.
//
// Latest version of this source code can be found here:
// https://github.com/xplorer2716/OberheimXpanderMidiSpec
//
// CURRENT VERSION IS: 2.2
// 2.2
// - option --clean: a copy of the file with the patches only
// 2.1
// - option --html: the patches as a web page
// 2.0
// - multi patches (Xpander, Matrix-12 with an unverified layout), synthesis
// - new display, command line options, portable C++17
// 1.2
// - fix negative quantized modulation values
// 1.1
// - modulation destinations names were shown as sources
// - wrong modulation amount when quantized modulations were defined.
// 1.0
// - first release
//
// Implements FTR-CLI-001, FTR-WEB-001, FTR-CLN-001
//============================================================================

#include "HtmlExport.h"
#include "PatchPrinter.h"
#include "XpanderSysEx.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

// Knowing whether the output is a console depends on the system
#ifdef _WIN32
#include <io.h>
#include <windows.h>
#include <shellapi.h>
#else
#include <unistd.h>
#endif

static const char* const HELP =
	"Shows the patches of an Oberheim Xpander or Matrix-12 system exclusive file (.syx).\n"
	"\n"
	"  XpanderPatchViewer FILE [options]\n"
	"\n"
	"Without option: everything if the file holds a few patches, else the list and the synthesis.\n"
	"\n"
	"  --list          one entry for each patch, then the synthesis\n"
	"  --summary       the synthesis only\n"
	"  --single N      single patch N in full (0 to 99, can be given several times)\n"
	"  --multi N       multi patch N in full, then each single patch it uses\n"
	"  --no-singles    with --multi: without the single patches it uses\n"
	"  --all           every patch in full, then the synthesis\n"
	"  --html          a web page next to FILE, with the extension .html, then opens it (Windows\n"
	"                  only, and not if the output goes to a file)\n"
	"  --clean         a copy of FILE with its single and multi patches only, without the other\n"
	"                  messages. It is next to FILE: backup.syx gives backup-clean.syx\n"
	"  --no-color      no colours (also: NO_COLOR variable, or output to a file)\n"
	"  --help          this text\n"
	"\n"
	"https://github.com/xplorer2716/OberheimXpanderMidiSpec\n";

// RQ-CLI-001, DEC-CLI-001
struct Options {
	std::string fileName;
	bool showHelp = false;
	bool showList = false;
	bool showSummary = false;
	bool showAll = false;
	bool makeHtml = false;
	bool makeClean = false;
	std::vector<int> singles;	// numbers given with --single
	std::vector<int> multis;	// numbers given with --multi
	bool withSinglesOfMultis = true;
	bool useColours = true;
};

// Reads a patch number, 0 to 999. Returns -1 if the text is not a number.
// RQ-CLI-001
static int parseNumber(const std::string& text) {
	if (text.empty() || text.size() > 3) {
		return -1;
	}
	for (char character : text) {
		if (character < '0' || character > '9') {
			return -1;
		}
	}
	return std::stoi(text);
}

// Fills the options from the command line. Returns an error, or an empty text if
// everything is right.
// RQ-CLI-001, DEC-CLI-001
static std::string readOptions(int argc, char* argv[], Options& options) {
	for (int i = 1; i < argc; i++) {	// argv[0] is the name of the program
		const std::string argument = argv[i];
		if (argument == "--help") {
			options.showHelp = true;
		}
		else if (argument == "--list") {
			options.showList = true;
		}
		else if (argument == "--summary") {
			options.showSummary = true;
		}
		else if (argument == "--all") {
			options.showAll = true;
		}
		else if (argument == "--html") {
			options.makeHtml = true;
		}
		else if (argument == "--clean") {
			options.makeClean = true;
		}
		else if (argument == "--no-singles") {
			options.withSinglesOfMultis = false;
		}
		else if (argument == "--no-color") {
			options.useColours = false;
		}
		else if (argument == "--single" || argument == "--multi") {
			i++;	// the number is the next argument
			int number = -1;
			if (i < argc) {
				number = parseNumber(argv[i]);
			}
			if (number < 0) {
				return argument + " needs a patch number";
			}
			if (argument == "--single") {
				options.singles.push_back(number);
			}
			else {
				options.multis.push_back(number);
			}
		}
		else if (argument.substr(0, 2) == "--") {
			return "unknown option " + argument;
		}
		else if (options.fileName.empty()) {
			options.fileName = argument;
		}
		else {
			return "only one file at a time";
		}
	}
	if (options.fileName.empty() && !options.showHelp) {
		return "no file given";
	}
	return "";
}

// True if the output is a console that can show colours. They are refused if the
// variable NO_COLOR is set, see https://no-color.org
// RQ-CLI-004
static bool canUseColours() {
	const char* noColor = std::getenv("NO_COLOR");
	if (noColor != nullptr && noColor[0] != '\0') {
		return false;
	}
#ifdef _WIN32
	// The console of Windows needs to be asked to understand the colours
	if (_isatty(_fileno(stdout)) == 0) {
		return false;
	}
	HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
	DWORD mode = 0;
	if (!GetConsoleMode(console, &mode)) {
		return false;
	}
	return SetConsoleMode(console, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
#else
	return isatty(STDOUT_FILENO) != 0;
#endif
}

// Loads the whole file. Returns false if it cannot be opened.
// RQ-CLI-005
static bool loadFile(const std::string& fileName, std::vector<unsigned char>& bytes) {
	std::ifstream stream(fileName, std::ios::binary);
	if (!stream) {
		return false;
	}
	char character;
	while (stream.get(character)) {
		bytes.push_back(static_cast<unsigned char>(character));
	}
	return true;
}

// The folder of this program, with its last separator. Empty if it is not known.
// RQ-WEB-003
static std::string programFolder(const char* firstArgument) {
	std::string path = firstArgument;
#ifdef _WIN32
	char buffer[MAX_PATH];	// the first argument may be only a name, without folder
	const DWORD length = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
	if (length > 0 && length < MAX_PATH) {
		path = buffer;
	}
#endif
	return path.substr(0, path.find_last_of("/\\") + 1);
}

// "folder/patches.syx" gives "patches.syx"
// RQ-WEB-003
static std::string withoutFolder(const std::string& fileName) {
	return fileName.substr(fileName.find_last_of("/\\") + 1);
}

// "folder/patches.syx" gives "folder/patches"
// RQ-WEB-003, RQ-CLN-001
static std::string withoutExtension(const std::string& fileName) {
	const std::size_t dot = fileName.rfind('.');
	if (dot != std::string::npos && dot > fileName.size() - withoutFolder(fileName).size()) {
		return fileName.substr(0, dot);
	}
	return fileName;
}

// Writes the patches of the file, and nothing else, in a new file next to it.
// Returns false if it fails. A file that is already there is never replaced: it
// may be a backup.
// RQ-CLN-001, RQ-CLN-003, RQ-CLN-004, RQ-CLN-005, RQ-CLN-006, RQ-CLN-007, DEC-CLN-002
static bool makeCleanFile(const SysExFile& file, const std::string& fileName) {
	// First, what will not be in the new file although it looks like a patch
	for (const std::string& text : file.truncated) {
		std::fprintf(stderr, "Warning: left out, truncated: %s\n", text.c_str());
	}
	for (const UndecodedDump& dump : file.undecoded) {
		std::fprintf(stderr, "Warning: left out, wrong size: %s\n", dump.description.c_str());
	}
	if (file.patchDumps.empty()) {
		std::fprintf(stderr, "Error: no patch in this file, nothing to save.\n");
		return false;
	}

	const std::string cleanName = withoutExtension(fileName) + "-clean.syx";
	if (std::ifstream(cleanName)) {
		std::fprintf(stderr, "Error: %s already exists.\n", cleanName.c_str());
		return false;
	}
	std::ofstream stream(cleanName, std::ios::binary);
	for (unsigned char byte : file.patchDumps) {
		stream.put(static_cast<char>(byte));
	}
	stream.close();
	if (!stream) {
		std::fprintf(stderr, "Error: cannot write %s\n", cleanName.c_str());
		return false;
	}

	std::printf("Clean file: %s\n", cleanName.c_str());
	std::printf("Kept: %d single patches, %d multi patches, %d bytes of %d\n", static_cast<int>(file.singles.size()),
		static_cast<int>(file.multis.size()), static_cast<int>(file.patchDumps.size()), file.byteCount);
	std::printf("Removed: %d other Oberheim messages, %d of other makers, %d bytes outside of any message\n",
		file.otherOberheimCount, file.otherMakerCount, file.strayByteCount);
	if (file.missingEndCount > 0) {
		std::printf("Repaired: %d patches without their last byte F7\n", file.missingEndCount);
	}
	return true;
}

// Writes the web page next to the file. Returns false if it fails.
// RQ-WEB-003, RQ-WEB-004
static bool makeHtmlPage(const SysExFile& file, const std::string& fileName, const std::string& folder) {
	const std::string pageName = withoutExtension(fileName) + ".html";

	const std::string error = writeHtml(folder + "report.html", pageName, toJson(file, withoutFolder(fileName)));
	if (!error.empty()) {
		std::fprintf(stderr, "Error: %s.\n", error.c_str());
		return false;
	}
	std::printf("Web page: %s\n", pageName.c_str());
#ifdef _WIN32
	if (_isatty(_fileno(stdout)) != 0) {	// someone is there to see it
		ShellExecuteA(nullptr, "open", pageName.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
	}
#endif
	return true;
}

// RQ-CLI-002
static void showAllPatches(const Output& output, const SysExFile& file) {
	for (const MultiPatch& multi : file.multis) {
		printMulti(output, multi, file);
	}
	for (const SinglePatch& single : file.singles) {
		printSingle(output, single);
	}
	printUndecoded(output, file);
}

// Shows the patches given with --multi and --single. Returns false if one of them
// is not in the file.
// RQ-CLI-003
static bool showChosenPatches(const Output& output, const SysExFile& file, const Options& options) {
	bool areAllFound = true;

	// The single patches to show. One box for each number, so that a patch used by
	// several voices is shown once.
	std::vector<bool> isSingleWanted(1000, false);

	for (int program : options.multis) {
		bool isFound = false;
		for (const MultiPatch& multi : file.multis) {
			if (multi.program != program) {
				continue;
			}
			isFound = true;
			printMulti(output, multi, file);
			for (const MultiVoice& voice : multi.voices) {
				if (options.withSinglesOfMultis && findSingle(file, voice.singlePatch) != nullptr) {
					isSingleWanted[voice.singlePatch] = true;
				}
			}
		}
		if (!isFound) {
			std::fprintf(stderr, "Multi patch %d is not in this file.\n", program);
			areAllFound = false;
		}
	}

	for (int program : options.singles) {
		if (findSingle(file, program) != nullptr) {
			isSingleWanted[program] = true;
		}
		else {
			std::fprintf(stderr, "Single patch %d is not in this file.\n", program);
			areAllFound = false;
		}
	}
	for (int program = 0; program < 1000; program++) {
		if (isSingleWanted[program]) {
			printSingle(output, *findSingle(file, program));
		}
	}
	return areAllFound;
}

// RQ-CLI-002, RQ-CLI-005, RQ-CLI-006, RQ-CLI-007, DEC-CLI-002
int main(int argc, char* argv[]) {
	Options options;
	const std::string error = readOptions(argc, argv, options);
	if (!error.empty()) {
		std::fprintf(stderr, "Error: %s.\n\n%s", error.c_str(), HELP);
		return EXIT_FAILURE;
	}
	if (options.showHelp) {
		std::printf("%s", HELP);
		return EXIT_SUCCESS;
	}

	std::vector<unsigned char> bytes;
	if (!loadFile(options.fileName, bytes)) {
		std::fprintf(stderr, "Error: cannot read %s\n", options.fileName.c_str());
		return EXIT_FAILURE;
	}
	const SysExFile file = decodeFile(bytes);

	Output output;
	output.file = stdout;
	output.useColours = options.useColours && canUseColours();
	std::printf("Oberheim Xpander / Matrix-12 patch viewer: %s\n", options.fileName.c_str());

	if (options.makeClean) {
		if (makeCleanFile(file, options.fileName)) {
			return EXIT_SUCCESS;
		}
		return EXIT_FAILURE;
	}

	if (options.makeHtml) {
		if (makeHtmlPage(file, options.fileName, programFolder(argv[0]))) {
			return EXIT_SUCCESS;
		}
		return EXIT_FAILURE;
	}

	if (!options.singles.empty() || !options.multis.empty()) {
		if (showChosenPatches(output, file, options)) {
			return EXIT_SUCCESS;
		}
		return EXIT_FAILURE;
	}

	// Without any choice: everything for a small file (a multi patch and its six
	// single patches make 7), the list for a larger one
	const bool isChoiceMade = options.showAll || options.showList || options.showSummary;
	if (!isChoiceMade) {
		if (file.singles.size() + file.multis.size() <= 7) {
			options.showAll = true;
		}
		else {
			options.showList = true;
		}
	}
	if (options.showAll) {
		showAllPatches(output, file);
	}
	else if (options.showList) {
		printList(output, file);
	}
	printSynthesis(output, file);
	if (!isChoiceMade && options.showList) {
		std::printf("\nOne patch in full: --single N or --multi N. Every patch: --all. Other options: --help.\n");
	}

	if (file.singles.empty() && file.multis.empty()) {
		std::fprintf(stderr, "No patch could be decoded in this file.\n");
		return EXIT_FAILURE;
	}
	return EXIT_SUCCESS;
}
