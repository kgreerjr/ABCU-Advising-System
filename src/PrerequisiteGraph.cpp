//============================================================================
// Name        : PrerequisiteGraph.cpp
// Author      : Kenneth Greer Jr
// Date        : 11/22/2026
// Version     : 2.0
// Description : Depth-first search and topological sort for the prerequisite
//               graph. Pseudocode 2 used recursion, but a file with one long
//               chain of 100,000 courses would need 100,000 nested calls and
//               could crash the program, so the search keeps its own stack in
//               a vector instead. The logic is the same as the pseudocode
//============================================================================

#include "PrerequisiteGraph.h"

#include <algorithm>

void PrerequisiteGraph::addCourse(const std::string& courseNumber,
                                  const std::vector<std::string>& prerequisites) {
    auto [it, added] = adjacency.emplace(courseNumber, prerequisites);
    if (added) {
        insertionOrder.push_back(courseNumber);
        edges += prerequisites.size();
    }
}

// depth-first search from start, adds each course to order only after all of its prerequisites
// returns false only when stopAtFirstCycle is true and a loop was found
bool PrerequisiteGraph::visit(const std::string& start,
                              std::unordered_map<std::string, State>& state,
                              std::vector<std::string>& order,
                              std::vector<std::vector<std::string>>& cycles,
                              bool stopAtFirstCycle) const {
    // one frame per course on the current path, same as a recursive call would have
    struct Frame {
        const std::string* course;
        const std::vector<std::string>* prerequisites;
        std::size_t next; // index of the next prerequisite to look at
    };
    std::vector<Frame> path;

    auto push = [&](const std::string& courseNumber) {
        auto it = adjacency.find(courseNumber);
        state[courseNumber] = State::InProgress;
        path.push_back({&it->first, &it->second, 0});
    };

    push(start);
    while (!path.empty()) {
        Frame& top = path.back();

        // every prerequisite handled, this course can be taken next
        if (top.next == top.prerequisites->size()) {
            state[*top.course] = State::Done;
            order.push_back(*top.course);
            path.pop_back();
            continue;
        }

        const std::string& prereq = (*top.prerequisites)[top.next++];
        if (adjacency.find(prereq) == adjacency.end()) continue; // not a real course, nothing to follow

        State prereqState = state[prereq];
        if (prereqState == State::InProgress) {
            // running into a course still in progress means the chain looped back on itself
            // the loop is everything on the path from that course down to here
            auto loopStart = std::find_if(path.begin(), path.end(),
                                          [&](const Frame& f) { return *f.course == prereq; });
            std::vector<std::string> cycle;
            for (auto it = loopStart; it != path.end(); ++it) {
                cycle.push_back(*it->course);
            }
            cycle.push_back(prereq);
            cycles.push_back(std::move(cycle));

            if (stopAtFirstCycle) return false;
        } else if (prereqState == State::Unvisited) {
            push(prereq);
        }
        // Done means it's already in order, skip it so no course is listed twice
    }
    return true;
}

PrerequisiteGraph::ChainResult PrerequisiteGraph::getPrerequisiteChain(const std::string& courseNumber) const {
    ChainResult result;
    if (adjacency.find(courseNumber) == adjacency.end()) {
        return result;
    }
    result.found = true;

    std::unordered_map<std::string, State> state;
    std::vector<std::vector<std::string>> cycles;
    if (!visit(courseNumber, state, result.order, cycles, true)) {
        result.circular = true;
        result.cycle = cycles.front();
        result.order.clear();
        return result;
    }

    // the course itself finishes last, drop it so only its prerequisites are left
    result.order.pop_back();
    return result;
}

PrerequisiteGraph::SortResult PrerequisiteGraph::topologicalSort() const {
    SortResult result;
    std::unordered_map<std::string, State> state;
    state.reserve(adjacency.size());
    result.order.reserve(adjacency.size());

    // start a search from every course not reached yet, so courses with no links still get sorted
    for (const std::string& courseNumber : insertionOrder) {
        if (state[courseNumber] == State::Unvisited) {
            visit(courseNumber, state, result.order, result.cycles, false);
        }
    }
    return result;
}
