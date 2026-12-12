//============================================================================
// Name        : main.cpp
// Author      : Kenneth Greer Jr
// Date        : 11/22/2026
// Version     : 2.0
// Description : ABCU Advising Assistance Program, enhanced for the CS 499
//               algorithms and data structures category. Same menu as
//               version 1.0 (300Project2.cpp from CS 300) with these changes
//                 - courses are stored in an AVL tree instead of an unbalanced
//                   BST, so loading a sorted file is O(n log n) instead of O(n^2)
//                 - option 3 also shows the full prerequisite chain in the
//                   order to take it, using a topological sort
//                 - new option 4 runs the benchmark
//                 - every line of input is read with getline, so a file name
//                   with spaces works and leftover words can't spill into the
//                   next prompt
//============================================================================

#include "Benchmark.h"
#include "CourseCatalog.h"
#include "InputUtils.h"

#include <iostream>
#include <string>

namespace {

// only the first 20 warnings get printed so a bad 100,000 line file doesn't flood the screen
constexpr std::size_t MAX_WARNINGS_SHOWN = 20;

// sizes for option 4, from the Module One plan
const std::vector<std::size_t> BENCHMARK_SIZES = {1000, 10000, 100000};

// prints a loop as A -> B -> A
void printCycle(const std::vector<std::string>& cycle) {
    for (size_t i = 0; i < cycle.size(); i++) {
        if (i > 0) std::cout << " -> ";
        std::cout << cycle[i];
    }
}

/**
 * Option 1: Prompt the user for a file name and load it
 */
void loadDataStructure(CourseCatalog& catalog) {
    std::string input;
    std::cout << "Enter the file name: ";
    // BUG FIX: version 1.0 used cin >> fileName, which stopped at the first space
    if (!std::getline(std::cin, input)) return;
    std::cout << std::endl;

    std::string fileName = cleanFileName(input);
    if (fileName.empty()) {
        std::cout << "No file name was entered." << std::endl << std::endl;
        return;
    }

    bool hadData = !catalog.empty();
    CourseCatalog::LoadReport report = catalog.loadFromFile(fileName);

    // show the warnings first so the result is the last thing on screen
    for (size_t i = 0; i < report.warnings.size() && i < MAX_WARNINGS_SHOWN; i++) {
        std::cout << report.warnings[i] << std::endl;
    }
    if (report.warnings.size() > MAX_WARNINGS_SHOWN) {
        std::cout << "... and " << report.warnings.size() - MAX_WARNINGS_SHOWN << " more warning(s)." << std::endl;
    }

    if (!report.success) {
        std::cout << "Error: " << report.error << std::endl;
        if (hadData) {
            std::cout << "The courses that were already loaded were kept." << std::endl;
        }
        std::cout << std::endl;
        return;
    }

    // the courses still load, but the advisor needs to know these chains can't be finished
    for (const auto& cycle : report.cycles) {
        std::cout << "Warning: Circular prerequisite found: ";
        printCycle(cycle);
        std::cout << std::endl;
    }

    std::cout << "Data loaded successfully. " << report.loaded << " course(s) loaded.";
    if (report.skipped > 0) {
        std::cout << " (" << report.skipped << " line(s) skipped)";
    }
    std::cout << std::endl << std::endl;
}

/**
 * Option 2: Print all courses in alphanumeric order
 */
void printCourseList(const CourseCatalog& catalog) {
    if (catalog.empty()) {
        std::cout << "No data loaded. Please select option 1 to load the data structure first." << std::endl;
        std::cout << std::endl;
        return;
    }
    std::cout << "Here is a sample schedule:" << std::endl;
    std::cout << std::endl;
    catalog.forEachInOrder([](const Course& course) {
        std::cout << course.courseNumber << ", " << course.courseTitle << std::endl;
    });
    std::cout << std::endl;
}

/**
 * Option 3: Prompt for a course number and print its info, its prerequisites,
 * and its full prerequisite chain
 */
void printCourseInfo(const CourseCatalog& catalog) {
    if (catalog.empty()) {
        std::cout << "No data loaded. Please select option 1 to load the data structure first." << std::endl;
        std::cout << std::endl;
        return;
    }

    std::string input;
    std::cout << "What course do you want to know about? ";
    if (!std::getline(std::cin, input)) return;
    std::cout << std::endl;

    std::string courseNumber = toUpper(trim(input));

    // check the format first, anything else can't be a course and isn't echoed back
    if (!isValidCourseNumber(courseNumber)) {
        std::cout << "That is not a valid course number. Course numbers are letters and digits, ex. CSCI300." << std::endl;
        std::cout << std::endl;
        return;
    }

    const Course* course = catalog.find(courseNumber);
    if (course == nullptr) {
        std::cout << "Course \"" << courseNumber << "\" not found." << std::endl;
        std::cout << std::endl;
        return;
    }

    // print course number and title on first line
    std::cout << course->courseNumber << ", " << course->courseTitle << std::endl;

    // print prerequisites on second line (course numbers only, comma-space separated)
    if (course->prerequisites.empty()) {
        std::cout << "Prerequisites: None" << std::endl;
        std::cout << std::endl;
        return;
    }
    std::cout << "Prerequisites: ";
    for (size_t i = 0; i < course->prerequisites.size(); i++) {
        if (i > 0) std::cout << ", ";
        std::cout << course->prerequisites[i];
        // a prerequisite missing from the file still shows, but the advisor can see it's missing
        if (catalog.find(course->prerequisites[i]) == nullptr) std::cout << " (not in course list)";
    }
    std::cout << std::endl;

    PrerequisiteGraph::ChainResult chain = catalog.prerequisiteChain(courseNumber);
    if (chain.circular) {
        std::cout << "Full prerequisite chain: can't be built because of a circular prerequisite: ";
        printCycle(chain.cycle);
        std::cout << std::endl << std::endl;
        return;
    }

    // only worth printing when it adds something past the direct prerequisites
    if (chain.order.size() > course->prerequisites.size()) {
        std::cout << std::endl << "Full prerequisite chain, in the order to take them:" << std::endl;
        for (size_t i = 0; i < chain.order.size(); i++) {
            const Course* prereq = catalog.find(chain.order[i]);
            std::cout << "  " << i + 1 << ". " << prereq->courseNumber << ", " << prereq->courseTitle << std::endl;
        }
    }
    std::cout << std::endl;
}

/**
 * Option 4: Run the benchmark on generated catalogs
 */
void runBenchmarkMode() {
    std::cout << "Running the benchmark on 1,000, 10,000, and 100,000 courses." << std::endl;
    std::cout << "The original tree on 100,000 sorted courses is the slow part, this can take a minute." << std::endl;
    std::cout << std::endl;
    runBenchmark(std::cout, BENCHMARK_SIZES);
}

} // namespace

int main() {
    CourseCatalog catalog;

    std::cout << "Welcome to the course planner." << std::endl;
    std::cout << std::endl;

    while (true) {
        // display menu
        std::cout << "  1. Load Data Structure." << std::endl;
        std::cout << "  2. Print Course List." << std::endl;
        std::cout << "  3. Print Course." << std::endl;
        std::cout << "  4. Run Benchmark." << std::endl;
        std::cout << "  9. Exit" << std::endl;
        std::cout << std::endl;
        std::cout << "What would you like to do? ";

        // read the whole line, so "1 2" or "3abc" is rejected instead of half used
        std::string input;
        if (!std::getline(std::cin, input)) {
            // BUG FIX: input was closed (Ctrl+D or the end of a piped file), version 1.0 looped forever here
            std::cout << std::endl;
            break;
        }
        std::cout << std::endl;

        std::optional<int> choice = parseMenuChoice(input);
        if (!choice) {
            std::cout << "That is not a valid option." << std::endl;
            std::cout << std::endl;
            continue;
        }

        switch (*choice) {
            case 1:
                // prompt for file name and load courses into the AVL tree and graph
                loadDataStructure(catalog);
                break;

            case 2:
                // print all courses sorted alphanumerically
                printCourseList(catalog);
                break;

            case 3:
                // print title, prerequisites, and the full chain for a specific course
                printCourseInfo(catalog);
                break;

            case 4:
                // compare the original tree, the AVL tree, and a hash table
                runBenchmarkMode();
                break;

            case 9:
                // exit the program
                std::cout << "Thank you for using the course planner!" << std::endl;
                return 0;

            default:
                // any unrecognized option
                std::cout << *choice << " is not a valid option." << std::endl;
                std::cout << std::endl;
                break;
        }
    }

    return 0;
}
