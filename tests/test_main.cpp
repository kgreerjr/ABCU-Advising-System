//============================================================================
// Name        : test_main.cpp
// Author      : Kenneth Greer Jr
// Date        : 11/22/2026
// Version     : 2.0
// Description : Unit tests for the enhanced advising program. Version 1.0 had
//               no tests at all. Uses a small CHECK macro instead of a test
//               framework so the tests build with the same one-line g++
//               command as the program
//============================================================================

#include "../src/AVLTree.h"
#include "../src/BinarySearchTree.h"
#include "../src/CourseCatalog.h"
#include "../src/InputUtils.h"
#include "../src/PrerequisiteGraph.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

int checksRun = 0;
int checksFailed = 0;

// records a failure with the line number but keeps going, so one run shows every failing check
#define CHECK(condition)                                                        \
    do {                                                                        \
        checksRun++;                                                            \
        if (!(condition)) {                                                     \
            checksFailed++;                                                     \
            std::cout << "  FAILED line " << __LINE__ << ": " #condition "\n";  \
        }                                                                       \
    } while (0)

Course makeCourse(const std::string& number) {
    return Course{number, "Title " + number, {}};
}

std::string numbered(int i) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "CS%06d", i);
    return buffer;
}

// the real CS 300 input file, as a string so the tests don't depend on where they're run from
const std::string SAMPLE_CSV =
    "MATH201,Discrete Mathematics,,\n"
    "CSCI300,Introduction to Algorithms,CSCI200,MATH201\n"
    "CSCI350,Operating Systems,CSCI300,\n"
    "CSCI101,Introduction to Programming in C++,CSCI100,\n"
    "CSCI100,Introduction to Computer Science,,\n"
    "CSCI301,Advanced Programming in C++,CSCI101,\n"
    "CSCI400,Large Software Development,CSCI301,CSCI350\n"
    "CSCI200,Data Structures,CSCI101,\n";

CourseCatalog::LoadReport loadString(CourseCatalog& catalog, const std::string& csv) {
    std::istringstream in(csv);
    return catalog.loadFromStream(in);
}

size_t positionOf(const std::vector<std::string>& list, const std::string& value) {
    return static_cast<size_t>(std::find(list.begin(), list.end(), value) - list.begin());
}

// ───────────────────────────────
// AVL TREE
// ───────────────────────────────

// test that a sorted insert stays balanced, this is the case that broke version 1.0
void testAvlStaysBalancedOnSortedInput() {
    AVLTree tree;
    const int n = 100000;
    for (int i = 0; i < n; i++) tree.insert(makeCourse(numbered(i)));

    CHECK(tree.size() == static_cast<size_t>(n));
    CHECK(tree.isValid());
    // an AVL tree is never taller than about 1.44 log2(n + 2)
    CHECK(tree.height() <= static_cast<int>(1.44 * std::log2(n + 2)));
}

// test that a reverse sorted insert stays balanced too
void testAvlStaysBalancedOnReverseInput() {
    AVLTree tree;
    for (int i = 5000; i > 0; i--) tree.insert(makeCourse(numbered(i)));
    CHECK(tree.isValid());
    CHECK(tree.height() <= static_cast<int>(1.44 * std::log2(5000 + 2)));
}

// test that the left-right and right-left double rotations keep the tree valid
void testAvlDoubleRotations() {
    AVLTree leftRight;
    for (const char* n : {"C", "A", "B"}) leftRight.insert(makeCourse(n));
    CHECK(leftRight.isValid());
    CHECK(leftRight.height() == 2);

    AVLTree rightLeft;
    for (const char* n : {"A", "C", "B"}) rightLeft.insert(makeCourse(n));
    CHECK(rightLeft.isValid());
    CHECK(rightLeft.height() == 2);
}

// test that in-order traversal comes out in alphanumeric order
void testAvlInOrderIsSorted() {
    AVLTree tree;
    for (const char* n : {"MATH201", "CSCI300", "CSCI100", "CSCI400", "CSCI101"}) tree.insert(makeCourse(n));

    std::vector<std::string> seen;
    tree.inOrder([&](const Course& c) { seen.push_back(c.courseNumber); });
    CHECK(std::is_sorted(seen.begin(), seen.end()));
    CHECK(seen.size() == 5);
}

// test that a duplicate course number is rejected and the first one is kept
void testAvlRejectsDuplicates() {
    AVLTree tree;
    CHECK(tree.insert(Course{"CSCI100", "First", {}}));
    CHECK(!tree.insert(Course{"CSCI100", "Second", {}}));
    CHECK(tree.size() == 1);
    CHECK(tree.find("CSCI100")->courseTitle == "First");
}

// test that find returns nullptr for a missing course and for an empty tree
void testAvlFindMissing() {
    AVLTree tree;
    CHECK(tree.find("CSCI100") == nullptr);
    tree.insert(makeCourse("CSCI100"));
    CHECK(tree.find("CSCI999") == nullptr);
    CHECK(tree.find("CSCI100") != nullptr);
}

// ───────────────────────────────
// ORIGINAL TREE (BENCHMARK BASELINE)
// ───────────────────────────────

// test that the original tree can take 100,000 sorted courses without a stack overflow, and is as tall as the list
void testBaselineHandlesDeepTree() {
    BinarySearchTree tree;
    const int n = 100000;
    for (int i = 0; i < n; i++) tree.insert(makeCourse(numbered(i)));
    CHECK(tree.height() == static_cast<size_t>(n));
    CHECK(tree.find(numbered(n - 1)) != nullptr);

    size_t visited = 0;
    tree.inOrder([&](const Course&) { visited++; });
    CHECK(visited == static_cast<size_t>(n));
    // the destructor runs at the end of this test, a recursive one would crash here
}

// ───────────────────────────────
// PREREQUISITE GRAPH
// ───────────────────────────────

// test that every prerequisite comes before the course that needs it
void testChainOrderIsValid() {
    CourseCatalog catalog;
    loadString(catalog, SAMPLE_CSV);
    PrerequisiteGraph::ChainResult chain = catalog.prerequisiteChain("CSCI400");

    CHECK(chain.found);
    CHECK(!chain.circular);
    CHECK(chain.order.size() == 7); // everything but CSCI400 itself

    // every course in the chain shows up after all of its own prerequisites
    for (size_t i = 0; i < chain.order.size(); i++) {
        for (const std::string& prereq : catalog.find(chain.order[i])->prerequisites) {
            CHECK(positionOf(chain.order, prereq) < i);
        }
    }
}

// test that a course with no prerequisites has an empty chain
void testChainForCourseWithNoPrereqs() {
    CourseCatalog catalog;
    loadString(catalog, SAMPLE_CSV);
    PrerequisiteGraph::ChainResult chain = catalog.prerequisiteChain("CSCI100");
    CHECK(chain.found);
    CHECK(chain.order.empty());
}

// test that a missing course is reported as not found
void testChainForMissingCourse() {
    CourseCatalog catalog;
    loadString(catalog, SAMPLE_CSV);
    CHECK(!catalog.prerequisiteChain("CSCI999").found);
}

// test that a two course loop is caught and the loop is reported
void testCycleDetected() {
    PrerequisiteGraph graph;
    graph.addCourse("A", {"B"});
    graph.addCourse("B", {"A"});
    graph.addCourse("C", {"A"});

    PrerequisiteGraph::ChainResult chain = graph.getPrerequisiteChain("C");
    CHECK(chain.circular);
    CHECK(chain.order.empty());
    CHECK(chain.cycle.size() == 3);
    CHECK(chain.cycle.front() == chain.cycle.back());

    CHECK(graph.topologicalSort().cycles.size() == 1);
}

// test that a diamond (two paths to the same course) lists the shared course once and isn't called a cycle
void testDiamondIsNotACycle() {
    PrerequisiteGraph graph;
    graph.addCourse("BASE", {});
    graph.addCourse("LEFT", {"BASE"});
    graph.addCourse("RIGHT", {"BASE"});
    graph.addCourse("TOP", {"LEFT", "RIGHT"});

    PrerequisiteGraph::ChainResult chain = graph.getPrerequisiteChain("TOP");
    CHECK(!chain.circular);
    CHECK(chain.order.size() == 3);
    CHECK(std::count(chain.order.begin(), chain.order.end(), "BASE") == 1);
    CHECK(graph.topologicalSort().cycles.empty());
}

// test that a 100,000 course chain doesn't overflow the stack, the reason the search isn't recursive
void testVeryLongChain() {
    PrerequisiteGraph graph;
    const int n = 100000;
    graph.addCourse(numbered(0), {});
    for (int i = 1; i < n; i++) graph.addCourse(numbered(i), {numbered(i - 1)});

    PrerequisiteGraph::ChainResult chain = graph.getPrerequisiteChain(numbered(n - 1));
    CHECK(chain.order.size() == static_cast<size_t>(n - 1));
    CHECK(chain.order.front() == numbered(0));

    PrerequisiteGraph::SortResult sorted = graph.topologicalSort();
    CHECK(sorted.order.size() == static_cast<size_t>(n));
    CHECK(sorted.cycles.empty());
}

// ───────────────────────────────
// LOADING AND VALIDATION
// ───────────────────────────────

// test that the real CS 300 file loads with no warnings
void testSampleLoads() {
    CourseCatalog catalog;
    CourseCatalog::LoadReport report = loadString(catalog, SAMPLE_CSV);
    CHECK(report.success);
    CHECK(report.loaded == 8);
    CHECK(report.skipped == 0);
    CHECK(report.warnings.empty());
    CHECK(report.cycles.empty());
    CHECK(catalog.find("CSCI300")->prerequisites.size() == 2);
}

// test that a file name with spaces opens, version 1.0's cin >> fileName couldn't do this
void testFileNameWithSpaces() {
    namespace fs = std::filesystem;
    fs::path path = fs::temp_directory_path() / "CS 300 ABCU test input.csv";
    {
        std::ofstream out(path);
        out << SAMPLE_CSV;
    }
    CourseCatalog catalog;
    CourseCatalog::LoadReport report = catalog.loadFromFile(path.string());
    CHECK(report.success);
    CHECK(report.loaded == 8);
    fs::remove(path);
}

// test that a missing file and a folder are both refused
void testBadPathsRefused() {
    CourseCatalog catalog;
    CHECK(!catalog.loadFromFile("this_file_does_not_exist.csv").success);
    CHECK(!catalog.loadFromFile(std::filesystem::temp_directory_path().string()).success);
}

// test that a failed load keeps the courses already loaded
void testFailedLoadKeepsOldData() {
    CourseCatalog catalog;
    loadString(catalog, SAMPLE_CSV);
    CourseCatalog::LoadReport report = loadString(catalog, ",,,\nnot a valid line\n");
    CHECK(!report.success);
    CHECK(catalog.size() == 8);
}

// test that reloading replaces the old courses instead of mixing them together
void testReloadReplaces() {
    CourseCatalog catalog;
    loadString(catalog, SAMPLE_CSV);
    loadString(catalog, "BIO101,Biology,,\n");
    CHECK(catalog.size() == 1);
    CHECK(catalog.find("CSCI100") == nullptr);
}

// test that bad lines are skipped with a warning and the good lines still load
void testBadLinesSkipped() {
    std::string csv =
        "CSCI100,Intro,,\n"
        "CSCI100,Duplicate,,\n"                       // duplicate
        "MATH1,Bad\x1b[31mTitle\n"                    // escape code in title
        "CSCI500,Seminar,CSCI500\n"                   // lists itself
        "BAD-NUM,Hyphen\n"                            // bad course number
        "CSCI600\n"                                   // no title
        "CSCI700," + std::string(101, 'x') + "\n"     // title too long
        "CSCI800,Too Many,A,B,C,D,E,F,G,H,I,J,K\n"    // 11 prerequisites
        "CSCI900," + std::string(1100, 'y') + "\n";   // line too long
    CourseCatalog catalog;
    CourseCatalog::LoadReport report = loadString(catalog, csv);
    CHECK(report.success);
    CHECK(report.loaded == 1);
    CHECK(report.skipped == 8);
    CHECK(report.warnings.size() == 8);
}

// test that the warnings never repeat the raw line, so control characters in a file can't reach the screen
void testWarningsHaveNoControlCharacters() {
    CourseCatalog catalog;
    CourseCatalog::LoadReport report = loadString(catalog, "CSCI100,Intro\nX\x1b[2J,Clear Screen\n");
    for (const std::string& warning : report.warnings) {
        CHECK(warning.find('\x1b') == std::string::npos);
    }
}

// test that the Excel byte order mark doesn't break the first course
void testByteOrderMarkStripped() {
    CourseCatalog catalog;
    CourseCatalog::LoadReport report = loadString(catalog, "\xEF\xBB\xBF" "CSCI100,Intro,,\n");
    CHECK(report.success);
    CHECK(catalog.find("CSCI100") != nullptr);
}

// test that an unknown prerequisite warns but the course still loads, like version 1.0
void testUnknownPrereqWarns() {
    CourseCatalog catalog;
    CourseCatalog::LoadReport report = loadString(catalog, "CSCI400,Capstone,CSCI450\n");
    CHECK(report.loaded == 1);
    CHECK(report.warnings.size() == 1);
    CHECK(catalog.find("CSCI400")->prerequisites.size() == 1);
    CHECK(catalog.prerequisiteChain("CSCI400").order.empty());
}

// test that a loop in the file is reported after loading
void testLoadReportsCycles() {
    CourseCatalog catalog;
    CourseCatalog::LoadReport report = loadString(catalog, "A1,One,B1\nB1,Two,A1\nC1,Three,\n");
    CHECK(report.success);
    CHECK(report.cycles.size() == 1);
}

// ───────────────────────────────
// INPUT HELPERS
// ───────────────────────────────

// test that only a whole number counts as a menu choice
void testParseMenuChoice() {
    CHECK(parseMenuChoice("1") == 1);
    CHECK(parseMenuChoice("  9  ") == 9);
    CHECK(!parseMenuChoice(""));
    CHECK(!parseMenuChoice("abc"));
    CHECK(!parseMenuChoice("1 2"));
    CHECK(!parseMenuChoice("3abc"));
    CHECK(!parseMenuChoice("99999999999999999999"));
}

// test that quotes and escaped spaces from a dragged-in file are cleaned up
void testCleanFileName() {
    CHECK(cleanFileName("  courses.csv ") == "courses.csv");
    CHECK(cleanFileName("\"CS 300 ABCU_Advising_Program_Input.csv\"") == "CS 300 ABCU_Advising_Program_Input.csv");
    CHECK(cleanFileName("CS\\ 300\\ ABCU_Advising_Program_Input.csv") == "CS 300 ABCU_Advising_Program_Input.csv");
}

// test the course number and title rules
void testValidators() {
    CHECK(isValidCourseNumber("CSCI300"));
    CHECK(!isValidCourseNumber(""));
    CHECK(!isValidCourseNumber("CSCI-300"));
    CHECK(!isValidCourseNumber(std::string(17, 'A')));
    CHECK(isValidTitle("Introduction to Programming in C++"));
    CHECK(!isValidTitle("Tab\tInside"));
    CHECK(!isValidTitle(std::string(101, 'x')));
}

} // namespace

int main() {
    struct Test { const char* name; void (*run)(); };
    const std::vector<Test> tests = {
        {"AVL stays balanced on sorted input", testAvlStaysBalancedOnSortedInput},
        {"AVL stays balanced on reverse input", testAvlStaysBalancedOnReverseInput},
        {"AVL double rotations", testAvlDoubleRotations},
        {"AVL in-order is sorted", testAvlInOrderIsSorted},
        {"AVL rejects duplicates", testAvlRejectsDuplicates},
        {"AVL find missing", testAvlFindMissing},
        {"Original tree handles 100,000 levels", testBaselineHandlesDeepTree},
        {"Chain order is valid", testChainOrderIsValid},
        {"Chain for course with no prerequisites", testChainForCourseWithNoPrereqs},
        {"Chain for missing course", testChainForMissingCourse},
        {"Cycle detected", testCycleDetected},
        {"Diamond is not a cycle", testDiamondIsNotACycle},
        {"100,000 course chain", testVeryLongChain},
        {"Sample file loads", testSampleLoads},
        {"File name with spaces", testFileNameWithSpaces},
        {"Bad paths refused", testBadPathsRefused},
        {"Failed load keeps old data", testFailedLoadKeepsOldData},
        {"Reload replaces", testReloadReplaces},
        {"Bad lines skipped", testBadLinesSkipped},
        {"Warnings have no control characters", testWarningsHaveNoControlCharacters},
        {"Byte order mark stripped", testByteOrderMarkStripped},
        {"Unknown prerequisite warns", testUnknownPrereqWarns},
        {"Load reports cycles", testLoadReportsCycles},
        {"Parse menu choice", testParseMenuChoice},
        {"Clean file name", testCleanFileName},
        {"Validators", testValidators},
    };

    for (const Test& test : tests) {
        int failedBefore = checksFailed;
        test.run();
        std::cout << (checksFailed == failedBefore ? "PASS  " : "FAIL  ") << test.name << "\n";
    }

    std::cout << "\n" << tests.size() << " tests, " << checksRun << " checks, " << checksFailed << " failed\n";
    return checksFailed == 0 ? 0 : 1;
}
