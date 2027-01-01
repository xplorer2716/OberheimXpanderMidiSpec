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
// Command line: shows the single and multi patches of a .syx file.
// Decoding: XpanderSysEx. Meaning: PatchAnalysis. Display: PatchPrinter.
//
// Latest version of this source code can be found here:
// https://github.com/xplorer2716/OberheimXpanderMidiSpec
//============================================================================
// CURRENT VERSION IS: 2.0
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
//============================================================================

#include "PatchPrinter.h"
#include "XpanderSysEx.h"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <set>
#include <string>
#include <vector>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

namespace {

using namespace xpander;

const char* const HELP =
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
	"  --no-color      no colours (also: NO_COLOR variable, or output to a file)\n"
	"  --help          this text\n"
	"\n"
	"https://github.com/xplorer2716/OberheimXpanderMidiSpec\n";

struct Options {
	enum class View { Automatic, List, Summary, Patches, All };
	View view = View::Automatic;
	std::string fileName;
	std::vector<int> singles;
	std::vector<int> multis;
	bool withSinglesOfMultis = true;
	bool useColours = true;
	bool showHelp = false;
};

std::optional<int> parseProgram(const std::string& text) {
	if (text.empty() || text.size() > 3 || text.find_first_not_of("0123456789") != std::string::npos) {
		return std::nullopt;
	}
	return std::stoi(text);
}

// Returns the error, empty if there is none
std::string parseArguments(const std::vector<std::string>& arguments, Options& options) {
	for (std::size_t i = 0; i < arguments.size(); ++i) {
		const std::string& argument = arguments[i];
		if (argument == "--help" || argument == "-h" || argument == "/?") {
			options.showHelp = true;
		}
		else if (argument == "--list") {
			options.view = Options::View::List;
		}
		else if (argument == "--summary") {
			options.view = Options::View::Summary;
		}
		else if (argument == "--all") {
			options.view = Options::View::All;
		}
		else if (argument == "--no-singles") {
			options.withSinglesOfMultis = false;
		}
		else if (argument == "--no-color") {
			options.useColours = false;
		}
		else if (argument == "--single" || argument == "--multi") {
			const std::optional<int> program = i + 1 < arguments.size() ? parseProgram(arguments[i + 1]) : std::nullopt;
			if (!program) {
				return argument + " needs a patch number";
			}
			(argument == "--single" ? options.singles : options.multis).push_back(*program);
			options.view = Options::View::Patches;
			++i;
		}
		else if (argument.rfind("--", 0) == 0) {
			return "unknown option " + argument;
		}
		else if (options.fileName.empty()) {
			options.fileName = argument;
		}
		else {
			return "only one file at a time";
		}
	}
	return options.fileName.empty() && !options.showHelp ? "no file given" : "";
}

// Colours only on a console that understands them. See https://no-color.org
bool canUseColours() {
#ifdef _WIN32
	if (_isatty(_fileno(stdout)) == 0) {
		return false;
	}
	char* noColor = nullptr;
	std::size_t length = 0;
	const bool isRefused = _dupenv_s(&noColor, &length, "NO_COLOR") == 0 && length > 1;
	std::free(noColor);
	const HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
	DWORD mode = 0;
	return !isRefused && GetConsoleMode(console, &mode) != 0
		&& SetConsoleMode(console, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
#else
	const char* noColor = std::getenv("NO_COLOR");
	const char* terminal = std::getenv("TERM");
	return isatty(STDOUT_FILENO) != 0 && (noColor == nullptr || *noColor == '\0')
		&& terminal != nullptr && std::string(terminal) != "dumb";
#endif
}

std::optional<Bytes> readFile(const std::string& fileName) {
	std::ifstream stream(fileName, std::ios::binary);
	if (!stream) {
		return std::nullopt;
	}
	return Bytes(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
}

void showEverything(PatchPrinter& printer, const SysExFile& file) {
	for (const MultiPatch& multi : file.multis) {
		printer.printMulti(multi);
	}
	for (const SinglePatch& single : file.singles) {
		printer.printSingle(single);
	}
}

// The single patches asked for, and those of the multi patches. Returns false if
// a patch that was asked for is not in the file.
bool showPatches(PatchPrinter& printer, const SysExFile& file, const Options& options) {
	bool isComplete = true;
	std::set<int> singles(options.singles.begin(), options.singles.end());
	for (const int program : options.multis) {
		bool isFound = false;
		for (const MultiPatch& multi : file.multis) {
			if (multi.program != program) {
				continue;
			}
			isFound = true;
			printer.printMulti(multi);
			for (const MultiVoice& voice : multi.voices) {
				if (options.withSinglesOfMultis && voice.singlePatch && file.findSingle(*voice.singlePatch) != nullptr) {
					singles.insert(*voice.singlePatch);
				}
			}
		}
		if (!isFound) {
			std::cerr << "Multi patch " << program << " is not in this file.\n";
			isComplete = false;
		}
	}
	for (const int program : singles) {
		if (const SinglePatch* single = file.findSingle(program)) {
			printer.printSingle(*single);
		}
		else {
			std::cerr << "Single patch " << program << " is not in this file.\n";
			isComplete = false;
		}
	}
	return isComplete;
}

bool show(PatchPrinter& printer, const SysExFile& file, const Options& options) {
	constexpr std::size_t FEW_PATCHES = 7;	// a multi patch and its six single patches
	Options::View view = options.view;
	if (view == Options::View::Automatic) {
		view = file.singles.size() + file.multis.size() <= FEW_PATCHES ? Options::View::All : Options::View::List;
	}
	switch (view) {
	case Options::View::Patches:
		return showPatches(printer, file, options);
	case Options::View::All:
		showEverything(printer, file);
		printer.printUndecoded();
		break;
	case Options::View::List:
		printer.printList();
		break;
	case Options::View::Summary:
	case Options::View::Automatic:
		break;
	}
	printer.printSynthesis();
	if (options.view == Options::View::Automatic && view == Options::View::List) {
		std::cout << "\nOne patch in full: --single N or --multi N. Every patch: --all. Other options: --help.\n";
	}
	return true;
}

}	// namespace

int main(int argc, char* argv[]) {
	Options options;
	const std::string error = parseArguments({argv + 1, argv + argc}, options);
	if (!error.empty()) {
		std::cerr << "Error: " << error << ".\n\n" << HELP;
		return EXIT_FAILURE;
	}
	if (options.showHelp) {
		std::cout << HELP;
		return EXIT_SUCCESS;
	}
	const std::optional<Bytes> bytes = readFile(options.fileName);
	if (!bytes) {
		std::cerr << "Error: cannot read " << options.fileName << "\n";
		return EXIT_FAILURE;
	}

	const SysExFile file = decodeFile(*bytes);
	PatchPrinter printer(std::cout, file, options.useColours && canUseColours());
	std::cout << "Oberheim Xpander / Matrix-12 patch viewer: " << options.fileName << "\n";
	const bool isComplete = show(printer, file, options);
	if (file.singles.empty() && file.multis.empty()) {
		std::cerr << "No patch could be decoded in this file.\n";
		return EXIT_FAILURE;
	}
	return isComplete ? EXIT_SUCCESS : EXIT_FAILURE;
}
