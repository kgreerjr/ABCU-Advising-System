//============================================================================
// Name        : Benchmark.h
// Author      : Kenneth Greer Jr
// Date        : 11/22/2026
// Version     : 2.0
// Description : Benchmark mode (menu option 4). Times the original tree, the
//               AVL tree, and a hash table on generated catalogs so the Big O
//               trade-offs in the narrative are backed by real numbers
//============================================================================

#pragma once

#include <cstddef>
#include <ostream>
#include <vector>

/**
 * Runs every benchmark for each catalog size and prints the tables to out
 * The data is generated in memory with a fixed seed, so file reading isn't
 * part of the timing and every run on the same computer uses the same courses
 */
void runBenchmark(std::ostream& out, const std::vector<std::size_t>& sizes);
