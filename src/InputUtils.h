//============================================================================
// Name        : InputUtils.h
// Author      : Kenneth Greer Jr
// Date        : 11/22/2026
// Version     : 2.0
// Description : String helpers for the CSV parser and the menu. trim, toUpper,
//               and splitCSV are carried over from version 1.0. The rest are
//               new so every piece of user input gets checked before the
//               program acts on it
//============================================================================

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

// limits for one course, anything past these gets the line skipped
constexpr std::size_t MAX_COURSE_NUMBER_LENGTH = 16;
constexpr std::size_t MAX_TITLE_LENGTH = 100;

std::string trim(const std::string& str);
std::string toUpper(const std::string& str);
std::vector<std::string> splitCSV(const std::string& line);

// 1 to 16 letters and digits only, ex. CSCI300
bool isValidCourseNumber(const std::string& courseNumber);

// 1 to 100 characters with no control characters, so a title can't send escape codes to the terminal
bool isValidTitle(const std::string& title);

// whole line must be a number, "1 2" or "3abc" don't count - returns nothing if it isn't one
std::optional<int> parseMenuChoice(const std::string& input);

// trims the name and undoes the quotes or "\ " a Mac terminal adds when a file is dragged in
std::string cleanFileName(const std::string& input);
