//============================================================================
// Name        : Benchmark.cpp
// Author      : Kenneth Greer Jr
// Date        : 11/22/2026
// Version     : 2.0
// Description : Benchmark mode. For each catalog size it times
//                 - load, search every course, and build the sorted list for
//                   the original BST, the AVL tree, and a hash table
//                   (unordered_map), with the input in random and in sorted order
//                 - the prerequisite check, version 1.0's vector scan against
//                   the new unordered_set
//                 - a full topological sort of every course
//               Uses std::chrono::steady_clock since it can't jump if the
//               system clock changes in the middle of a run
//============================================================================

#include "Benchmark.h"

#include "AVLTree.h"
#include "BinarySearchTree.h"
#include "Course.h"
#include "PrerequisiteGraph.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <iomanip>
#include <random>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace {

// fixed seed so every run on the same computer builds the same catalog and the results can be compared
// the shuffle and the random number ranges can be done differently by different compilers, so a Mac
// build and a Linux build make slightly different catalogs (ex. 993 vs 994 prerequisites at 1,000 courses)
constexpr unsigned BENCHMARK_SEED = 499;

// results get added in here so the compiler can't skip work it thinks is unused
volatile std::size_t sink = 0;

template <typename Work>
double timeMs(Work work) {
    auto start = std::chrono::steady_clock::now();
    work();
    auto stop = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(stop - start).count();
}

// CS000000, CS000001, ... zero padded so alphanumeric order matches number order
std::string makeCourseNumber(std::size_t i) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "CS%06zu", i);
    return buffer;
}

// builds n courses in sorted order, each with 0 to 2 prerequisites picked from earlier courses
// prerequisites only point backward, so the generated graph never has a loop
std::vector<Course> makeCatalog(std::size_t n, std::mt19937& rng) {
    std::vector<Course> courses(n);
    for (std::size_t i = 0; i < n; i++) {
        courses[i].courseNumber = makeCourseNumber(i);
        courses[i].courseTitle = "Generated Course " + std::to_string(i);
        if (i == 0) continue;

        std::uniform_int_distribution<std::size_t> pick(0, i - 1);
        int prereqCount = static_cast<int>(rng() % 3);
        for (int p = 0; p < prereqCount; p++) {
            std::string prereq = makeCourseNumber(pick(rng));
            auto& list = courses[i].prerequisites;
            if (std::find(list.begin(), list.end(), prereq) == list.end()) {
                list.push_back(prereq);
            }
        }
    }
    return courses;
}

struct StructureResult {
    const char* name;
    double loadMs;
    double searchMs;
    double sortedListMs;
    std::string height;
};

// times one tree type - BinarySearchTree and AVLTree have the same insert, find, and inOrder
template <typename Tree>
StructureResult timeTree(const char* name, const std::vector<Course>& input,
                         const std::vector<std::string>& lookups) {
    Tree tree;
    std::vector<Course> copy = input; // copied before the timer so only the inserts are timed

    double loadMs = timeMs([&] {
        for (Course& course : copy) tree.insert(std::move(course));
    });

    double searchMs = timeMs([&] {
        std::size_t found = 0;
        for (const std::string& number : lookups) {
            if (tree.find(number) != nullptr) found++;
        }
        sink = sink + found;
    });

    // a tree is already in order, building the list is one O(n) traversal
    double sortedListMs = timeMs([&] {
        std::vector<const Course*> list;
        list.reserve(tree.size());
        tree.inOrder([&](const Course& course) { list.push_back(&course); });
        sink = sink + list.size();
    });

    return {name, loadMs, searchMs, sortedListMs, std::to_string(tree.height())};
}

// the hash table finds a course in O(1) on average but keeps no order, so the list needs an O(n log n) sort
StructureResult timeHashTable(const std::vector<Course>& input, const std::vector<std::string>& lookups) {
    std::unordered_map<std::string, Course> table;
    std::vector<Course> copy = input;

    double loadMs = timeMs([&] {
        for (Course& course : copy) {
            std::string key = course.courseNumber;
            table.emplace(std::move(key), std::move(course));
        }
    });

    double searchMs = timeMs([&] {
        std::size_t found = 0;
        for (const std::string& number : lookups) {
            if (table.find(number) != table.end()) found++;
        }
        sink = sink + found;
    });

    double sortedListMs = timeMs([&] {
        std::vector<const Course*> list;
        list.reserve(table.size());
        for (const auto& entry : table) list.push_back(&entry.second);
        std::sort(list.begin(), list.end(), [](const Course* a, const Course* b) {
            return a->courseNumber < b->courseNumber;
        });
        sink = sink + list.size();
    });

    return {"Hash table", loadMs, searchMs, sortedListMs, "n/a"};
}

void printStructureTable(std::ostream& out, std::size_t n, const char* order,
                         const std::vector<StructureResult>& results) {
    out << n << " courses, " << order << " order" << "\n";
    out << "  " << std::left << std::setw(14) << "Structure"
        << std::right << std::setw(12) << "Load (ms)"
        << std::setw(14) << "Search (ms)"
        << std::setw(18) << "Sorted list (ms)"
        << std::setw(10) << "Height" << "\n";
    for (const StructureResult& r : results) {
        out << "  " << std::left << std::setw(14) << r.name << std::right << std::fixed << std::setprecision(2)
            << std::setw(12) << r.loadMs
            << std::setw(14) << r.searchMs
            << std::setw(18) << r.sortedListMs
            << std::setw(10) << r.height << "\n";
    }
    out << "\n";
}

// version 1.0's check - loop through every course number for every prerequisite
double timeVectorPrereqCheck(const std::vector<Course>& courses) {
    return timeMs([&] {
        std::vector<std::string> allNumbers;
        for (const Course& course : courses) allNumbers.push_back(course.courseNumber);

        std::size_t found = 0;
        for (const Course& course : courses) {
            for (const std::string& prereq : course.prerequisites) {
                for (const std::string& number : allNumbers) {
                    if (number == prereq) { found++; break; }
                }
            }
        }
        sink = sink + found;
    });
}

// version 2.0's check - one hash lookup per prerequisite
double timeSetPrereqCheck(const std::vector<Course>& courses) {
    return timeMs([&] {
        std::unordered_set<std::string> allNumbers;
        for (const Course& course : courses) allNumbers.insert(course.courseNumber);

        std::size_t found = 0;
        for (const Course& course : courses) {
            for (const std::string& prereq : course.prerequisites) {
                if (allNumbers.count(prereq) > 0) found++;
            }
        }
        sink = sink + found;
    });
}

} // namespace

void runBenchmark(std::ostream& out, const std::vector<std::size_t>& sizes) {
    out << "Benchmark results (times are in milliseconds and will vary by computer)" << "\n";
    out << "Search = looking up every course once, in random order" << "\n";
    out << "Sorted list = getting every course in alphanumeric order for option 2" << "\n\n";

    for (std::size_t n : sizes) {
        std::mt19937 rng(BENCHMARK_SEED);
        std::vector<Course> sortedInput = makeCatalog(n, rng);

        std::vector<Course> randomInput = sortedInput;
        std::shuffle(randomInput.begin(), randomInput.end(), rng);

        // look courses up in a different random order than they went in
        std::vector<std::string> lookups;
        lookups.reserve(n);
        for (const Course& course : sortedInput) lookups.push_back(course.courseNumber);
        std::shuffle(lookups.begin(), lookups.end(), rng);

        // same three structures on the same courses, first shuffled and then already sorted
        for (int pass = 0; pass < 2; pass++) {
            const std::vector<Course>& input = (pass == 0) ? randomInput : sortedInput;
            std::vector<StructureResult> results;
            results.push_back(timeTree<BinarySearchTree>("Original BST", input, lookups));
            results.push_back(timeTree<AVLTree>("AVL tree", input, lookups));
            results.push_back(timeHashTable(input, lookups));
            printStructureTable(out, n, (pass == 0) ? "random" : "sorted", results);
        }

        std::size_t prereqTotal = 0;
        for (const Course& course : sortedInput) prereqTotal += course.prerequisites.size();

        out << "  Prerequisite check (" << prereqTotal << " prerequisites)" << "\n";
        out << std::fixed << std::setprecision(2);
        out << "    Vector scan (version 1.0):   " << std::setw(10) << timeVectorPrereqCheck(sortedInput) << " ms" << "\n";
        out << "    unordered_set (version 2.0): " << std::setw(10) << timeSetPrereqCheck(sortedInput) << " ms" << "\n";

        PrerequisiteGraph graph;
        for (const Course& course : sortedInput) graph.addCourse(course.courseNumber, course.prerequisites);
        PrerequisiteGraph::SortResult sorted;
        double sortMs = timeMs([&] { sorted = graph.topologicalSort(); });
        out << "  Full topological sort (V = " << graph.courseCount() << ", E = " << graph.edgeCount() << "): "
            << sortMs << " ms" << "\n\n";
        sink = sink + sorted.order.size();
    }
}
