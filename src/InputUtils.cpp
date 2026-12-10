//============================================================================
// Name        : InputUtils.cpp
// Author      : Kenneth Greer Jr
// Date        : 11/22/2026
// Version     : 2.0
// Description : String helpers for the CSV parser and the menu
//============================================================================

#include "InputUtils.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <sstream>

/**
 * removes leading and trailing whitespace (spaces, tabs, carriage returns)
 */
std::string trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\r\n");
    size_t end   = str.find_last_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    return str.substr(start, end - start + 1);
}

/**
 * converts a string to uppercase and returns it
 */
std::string toUpper(const std::string& str) {
    std::string result = str;
    // cast to unsigned char first, passing a negative char to toupper is undefined behavior
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return result;
}

/**
 * splits a single CSV line on commas, trims each token
 */
std::vector<std::string> splitCSV(const std::string& line) {
    std::vector<std::string> tokens;
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, ',')) {
        tokens.push_back(trim(token));
    }
    return tokens;
}

bool isValidCourseNumber(const std::string& courseNumber) {
    if (courseNumber.empty() || courseNumber.size() > MAX_COURSE_NUMBER_LENGTH) return false;
    return std::all_of(courseNumber.begin(), courseNumber.end(),
                       [](unsigned char c) { return std::isalnum(c) != 0; });
}

bool isValidTitle(const std::string& title) {
    if (title.empty() || title.size() > MAX_TITLE_LENGTH) return false;
    // bytes 128 and up are allowed so titles with accented letters (UTF-8) still load
    return std::none_of(title.begin(), title.end(),
                        [](unsigned char c) { return c < 0x20 || c == 0x7F; });
}

std::optional<int> parseMenuChoice(const std::string& input) {
    std::string cleaned = trim(input);
    if (cleaned.empty()) return std::nullopt;

    int value = 0;
    const char* first = cleaned.data();
    const char* last = first + cleaned.size();
    auto [end, error] = std::from_chars(first, last, value);

    // from_chars stops at the first non-digit, so make sure it used the whole line
    if (error != std::errc() || end != last) return std::nullopt;
    return value;
}

std::string cleanFileName(const std::string& input) {
    std::string name = trim(input);

    // "file name.csv" or 'file name.csv'
    if (name.size() >= 2 && (name.front() == '"' || name.front() == '\'') && name.back() == name.front()) {
        return name.substr(1, name.size() - 2);
    }

    // file\ name.csv
    std::string unescaped;
    for (size_t i = 0; i < name.size(); i++) {
        if (name[i] == '\\' && i + 1 < name.size() && name[i + 1] == ' ') continue;
        unescaped += name[i];
    }
    return unescaped;
}
