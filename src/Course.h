//============================================================================
// Name        : Course.h
// Author      : Kenneth Greer Jr
// Date        : 11/22/2026
// Version     : 2.0
// Description : The Course record every data structure in the program shares.
//               Pulled out of 300Project2.cpp so the AVL tree, the original
//               tree, the hash table, and the prerequisite graph all use the
//               same type
//============================================================================

#pragma once

#include <string>
#include <vector>

/**
 * Holds a single course: its number, title, and direct prerequisite course numbers
 */
struct Course {
    std::string courseNumber;               // ex. "CSCI300", always uppercase
    std::string courseTitle;                // ex. "Introduction to Algorithms"
    std::vector<std::string> prerequisites; // direct prerequisites only, ex. {"CSCI200","MATH201"}
};
