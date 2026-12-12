//============================================================================
// Name        : CourseCatalog.h
// Author      : Kenneth Greer Jr
// Date        : 11/22/2026
// Version     : 2.0
// Description : Loads and holds the course data. Replaces loadCourses from
//               version 1.0. The AVL tree handles the sorted list and lookups,
//               and the prerequisite graph handles the full chains. A new file
//               is loaded into a fresh catalog first and only swapped in if it
//               worked, so a bad file never wipes out data already loaded
//============================================================================

#pragma once

#include "AVLTree.h"
#include "Course.h"
#include "PrerequisiteGraph.h"

#include <cstddef>
#include <cstdint>
#include <istream>
#include <string>
#include <vector>

class CourseCatalog {
public:
    // limits that keep a huge or hostile file from eating all the memory
    static constexpr std::size_t MAX_LINE_LENGTH = 1024;
    static constexpr std::size_t MAX_COURSES = 200000;
    static constexpr std::size_t MAX_PREREQUISITES = 10;
    static constexpr std::uintmax_t MAX_FILE_BYTES = 50ULL * 1024 * 1024; // 50 MB

    // what happened during a load, main decides how to show it
    struct LoadReport {
        bool success = false;
        std::string error;                           // why the load failed, empty on success
        std::size_t loaded = 0;
        std::size_t skipped = 0;
        std::vector<std::string> warnings;           // one per skipped line or unknown prerequisite
        std::vector<std::vector<std::string>> cycles; // circular prerequisites found after loading
    };

    /**
     * Loads a CSV file, replacing the current courses only if the load works
     */
    LoadReport loadFromFile(const std::string& fileName);

    /**
     * Same as loadFromFile but reads from any stream, the tests use this with strings
     */
    LoadReport loadFromStream(std::istream& in);

    const Course* find(const std::string& courseNumber) const { return tree.find(courseNumber); }
    PrerequisiteGraph::ChainResult prerequisiteChain(const std::string& courseNumber) const {
        return graph.getPrerequisiteChain(courseNumber);
    }

    // calls visit(course) for every course in alphanumeric order
    template <typename Visit>
    void forEachInOrder(Visit visit) const { tree.inOrder(visit); }

    std::size_t size() const { return tree.size(); }
    bool empty() const { return tree.empty(); }
    int treeHeight() const { return tree.height(); }

private:
    AVLTree tree;
    PrerequisiteGraph graph;
};
