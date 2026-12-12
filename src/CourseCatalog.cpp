//============================================================================
// Name        : CourseCatalog.cpp
// Author      : Kenneth Greer Jr
// Date        : 11/22/2026
// Version     : 2.0
// Description : CSV loading and validation. Version 1.0 read the file twice
//               and checked every prerequisite with a loop through a vector of
//               every course number, O(n) per check. This version reads the
//               file once, keeps the course numbers in an unordered_set, and
//               checks each prerequisite in O(1) on average. Every field is
//               validated before it goes into the tree
//============================================================================

#include "CourseCatalog.h"

#include "InputUtils.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <unordered_set>
#include <utility>

CourseCatalog::LoadReport CourseCatalog::loadFromFile(const std::string& fileName) {
    namespace fs = std::filesystem;
    LoadReport report;
    std::error_code ec;
    const std::string notOpened = "Could not open file \"" + fileName + "\". Please verify the file name and try again.";

    // only open regular files, a folder or a device file isn't a course list
    if (!fs::is_regular_file(fileName, ec)) {
        report.error = notOpened;
        return report;
    }

    // check the size before reading anything into memory
    std::uintmax_t bytes = fs::file_size(fileName, ec);
    if (ec || bytes > MAX_FILE_BYTES) {
        report.error = "The file is larger than 50 MB and was not loaded.";
        return report;
    }

    std::ifstream file(fileName);
    if (!file.is_open()) {
        report.error = notOpened;
        return report;
    }
    return loadFromStream(file);
}

CourseCatalog::LoadReport CourseCatalog::loadFromStream(std::istream& in) {
    LoadReport report;
    std::vector<Course> parsed;
    std::unordered_set<std::string> courseNumbers; // replaces the vector that was scanned for every prerequisite

    // Pass 1: read and validate each line once, remember every course number
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(in, line)) {
        lineNumber++;
        const std::string where = "Line " + std::to_string(lineNumber) + " skipped: ";

        // Excel adds a byte order mark to the start of some CSV files, it would make the first course number invalid
        if (lineNumber == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
            line.erase(0, 3);
        }

        if (line.size() > MAX_LINE_LENGTH) {
            report.warnings.push_back(where + "longer than 1024 characters.");
            report.skipped++;
            continue;
        }

        line = trim(line);
        if (line.empty()) continue;

        std::vector<std::string> tokens = splitCSV(line);

        // need at least a non-empty course number and a non-empty title
        // the warning shows the line number instead of the line, so bad characters never get printed
        if (tokens.size() < 2 || tokens[0].empty() || tokens[1].empty()) {
            report.warnings.push_back(where + "it needs a course number and a title.");
            report.skipped++;
            continue;
        }

        Course course;
        course.courseNumber = toUpper(tokens[0]);
        course.courseTitle  = tokens[1];

        if (!isValidCourseNumber(course.courseNumber)) {
            report.warnings.push_back(where + "a course number must be 1 to 16 letters and digits.");
            report.skipped++;
            continue;
        }
        if (!isValidTitle(course.courseTitle)) {
            report.warnings.push_back(where + "a title must be 1 to 100 characters with no control characters.");
            report.skipped++;
            continue;
        }

        // fields at index 2+ are prerequisites, skip empty tokens (trailing commas)
        bool badPrereq = false;
        for (size_t i = 2; i < tokens.size(); i++) {
            std::string prereq = toUpper(tokens[i]);
            if (prereq.empty()) continue;

            if (!isValidCourseNumber(prereq)) {
                report.warnings.push_back(where + "a prerequisite must be 1 to 16 letters and digits.");
                badPrereq = true;
                break;
            }
            // a course can't be its own prerequisite, that's a loop of one
            if (prereq == course.courseNumber) {
                report.warnings.push_back(where + course.courseNumber + " lists itself as a prerequisite.");
                badPrereq = true;
                break;
            }
            // the same prerequisite listed twice only needs to be stored once
            if (std::find(course.prerequisites.begin(), course.prerequisites.end(), prereq) == course.prerequisites.end()) {
                course.prerequisites.push_back(prereq);
            }
        }
        if (badPrereq) {
            report.skipped++;
            continue;
        }
        if (course.prerequisites.size() > MAX_PREREQUISITES) {
            report.warnings.push_back(where + "more than 10 prerequisites.");
            report.skipped++;
            continue;
        }

        // version 1.0 ignored duplicates without saying anything, now the advisor finds out
        if (courseNumbers.count(course.courseNumber) > 0) {
            report.warnings.push_back(where + course.courseNumber + " is a duplicate, the first one was kept.");
            report.skipped++;
            continue;
        }

        if (parsed.size() == MAX_COURSES) {
            report.error = "The file has more than 200,000 courses and was not loaded.";
            return report;
        }

        courseNumbers.insert(course.courseNumber);
        parsed.push_back(std::move(course));
    }

    if (parsed.empty()) {
        report.error = "No valid courses were found in the file.";
        return report;
    }

    // Pass 2: now that every course number is known, check prerequisites and build the new catalog
    CourseCatalog fresh;
    for (Course& course : parsed) {
        std::vector<std::string> knownPrereqs;
        for (const std::string& prereq : course.prerequisites) {
            // O(1) average lookup, version 1.0 looped through every course number here
            if (courseNumbers.count(prereq) > 0) {
                knownPrereqs.push_back(prereq);
            } else {
                // still kept on the course like version 1.0, but left out of the graph since there's nothing to follow
                report.warnings.push_back("Warning: Prerequisite \"" + prereq + "\" for \"" + course.courseNumber
                                          + "\" was not found in the course list.");
            }
        }
        fresh.graph.addCourse(course.courseNumber, knownPrereqs);
        fresh.tree.insert(std::move(course));
    }

    // one O(V + E) pass over the whole graph finds every circular prerequisite
    report.cycles = fresh.graph.topologicalSort().cycles;

    // only now replace the old data, a load that failed above never gets here
    *this = std::move(fresh);
    report.loaded = size();
    report.success = true;
    return report;
}
