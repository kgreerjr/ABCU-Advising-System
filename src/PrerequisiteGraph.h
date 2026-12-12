//============================================================================
// Name        : PrerequisiteGraph.h
// Author      : Kenneth Greer Jr
// Date        : 11/22/2026
// Version     : 2.0
// Description : Directed graph where each course points to its direct
//               prerequisites. Version 1.0 could only show a course's direct
//               prerequisites, so an advisor had to look each one up by hand
//               to find the full chain. A depth-first topological sort gives
//               the full chain in the order to take it in O(V + E) and catches
//               circular prerequisites along the way (Pseudocode 2 from the
//               Module One plan)
//============================================================================

#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

class PrerequisiteGraph {
public:
    // result of a full chain lookup for one course
    struct ChainResult {
        bool found = false;                  // false if the course isn't in the graph
        bool circular = false;               // true if the chain loops back on itself
        std::vector<std::string> order;      // every prerequisite, each one after its own prerequisites
        std::vector<std::string> cycle;      // the loop when circular is true, ex. {"A","B","A"}
    };

    // result of sorting the whole catalog
    struct SortResult {
        std::vector<std::string> order;              // every course, each one after its prerequisites
        std::vector<std::vector<std::string>> cycles; // every loop found, empty for a clean catalog
    };

    /**
     * Adds a course and its edges
     * Only pass prerequisites that are real courses, CourseCatalog filters out the rest
     */
    void addCourse(const std::string& courseNumber, const std::vector<std::string>& prerequisites);

    /**
     * Full prerequisite chain for one course in the order to take them, O(V + E) of the reachable part
     */
    ChainResult getPrerequisiteChain(const std::string& courseNumber) const;

    /**
     * Topological sort of every course, O(V + E)
     * Used after loading to warn about every circular prerequisite in the file
     */
    SortResult topologicalSort() const;

    std::size_t courseCount() const { return adjacency.size(); }
    std::size_t edgeCount() const { return edges; }

private:
    enum class State : unsigned char { Unvisited, InProgress, Done };

    std::unordered_map<std::string, std::vector<std::string>> adjacency; // course -> its direct prerequisites
    std::vector<std::string> insertionOrder;                             // file order, keeps the sort output repeatable
    std::size_t edges = 0;

    bool visit(const std::string& start,
               std::unordered_map<std::string, State>& state,
               std::vector<std::string>& order,
               std::vector<std::vector<std::string>>& cycles,
               bool stopAtFirstCycle) const;
};
