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
// EXPORT TO A WEB PAGE
//
// This file only writes the decoded patches as JSON, inside a page that is
// already made. Nothing here draws: the look of the page, its diagrams and its
// charts are in the folder "report". If you only want to understand the dumps,
// you can skip this file.
//============================================================================

#ifndef HTML_EXPORT_H
#define HTML_EXPORT_H

#include "XpanderSysEx.h"

#include <string>

// The content of the file, as JSON. "title" is the name shown in the page.
std::string toJson(const SysExFile& file, const std::string& title);

// Copies the page "templateName" to "pageName", with the JSON in it. Returns an
// error, or an empty text if everything is right.
std::string writeHtml(const std::string& templateName, const std::string& pageName, const std::string& json);

#endif	// HTML_EXPORT_H
