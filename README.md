# ABCU-Advising-System

A C++ console advising tool that loads a course catalog from a CSV file, prints every course in alphanumeric order, and shows a course's full prerequisite chain in the order to take it.

Version 2.0 is my CS 499 Enhancement Two (Algorithms and Data Structures). Version 1.0, the code as I submitted it for CS 300, is tagged [`v1.0-original`](../../tree/v1.0-original), and the full set of changes is in [pull request #1](../../pull/1).

## About

- Replaced an unbalanced binary search tree with an AVL tree owned by `unique_ptr`, so 100,000 sorted courses load in 11.9 ms instead of 41.4 seconds.
- Moved prerequisite validation from a linear scan of a vector to an `unordered_set`, taking the check for 100,000 courses from 6,299 ms down to 11 ms.
- Added a prerequisite graph with an iterative depth-first topological sort, O(V + E), that lists a course's full chain and reports circular prerequisites.
- Added a benchmark mode that times the original tree, the AVL tree, and a hash table on 1,000 to 100,000 generated courses in random and sorted order, plus 26 unit tests.

## Build and Run

Needs a C++17 compiler (g++ or clang++).

```
make            # builds ./abcu
make test       # builds and runs the 26 unit tests
./abcu
```

Without make:

```
g++ -std=c++17 -O2 -o abcu src/*.cpp
```

At option 1, enter `data/CS 300 ABCU_Advising_Program_Input.csv` (spaces are fine now). `data/circular_and_bad_lines.csv` shows the validation warnings and circular prerequisite detection. Option 4 runs the benchmark, which takes about a minute.

## Benchmark (100,000 courses, M1 Max MacBook Pro)

| Structure | Input order | Load (ms) | Search (ms) | Sorted list (ms) | Tree height |
|---|---|---|---|---|---|
| Original BST | Random | 28.8 | 29.4 | 1.4 | 44 |
| AVL tree | Random | 24.1 | 20.5 | 1.2 | 20 |
| Hash table | Random | 6.4 | 3.4 | 13.6 | n/a |
| Original BST | Sorted | 41,382.7 | 41,670.5 | 0.4 | 100,000 |
| AVL tree | Sorted | 11.9 | 20.5 | 0.4 | 17 |
| Hash table | Sorted | 6.3 | 3.4 | 13.0 | n/a |

The hash table finds courses fastest but keeps no order, so the sorted list for option 2 needs an O(n log n) sort. That is why the course list stays in the AVL tree and hashing is only used for the prerequisite check, where order doesn't matter.

## What Changed

| Version 1.0 | Version 2.0 | Why |
|---|---|---|
| Unbalanced binary search tree | AVL tree (`AVLTree.h`) | Sorted input made the old tree a linked list, O(n) search and O(n^2) load |
| Prerequisite check loops through a vector | `unordered_set` | O(n) per check down to O(1) average |
| Direct prerequisites only | Prerequisite graph with a DFS topological sort (`PrerequisiteGraph.cpp`) | Full chain in the order to take it, O(V + E), catches circular prerequisites |
| Raw `new` and `delete` | `unique_ptr` | No leaks or double frees, copying the tree is a compile error |
| Recursive insert into a tree that could be 100,000 levels deep | AVL tree stays 17 levels deep on the same file, and the baseline tree and prerequisite search use explicit stacks | 100,000 sorted courses crashed version 1.0 with a stack overflow |
| `cin >> fileName` | `getline` | The program couldn't open its own input file because of the spaces |
| No input limits | Course number, title, line, prerequisite, course count, and file size limits | A bad or hostile file can't crash the program or print escape codes |
| No tests | 26 tests in `tests/test_main.cpp` | |
| No benchmark | Option 4 (`Benchmark.cpp`) | Times the original tree, the AVL tree, and a hash table on 1,000 to 100,000 courses |

## Source Files

- **src/AVLTree.h** - self-balancing tree with rotations and an `isValid()` check the tests run after 100,000 sorted inserts
- **src/BinarySearchTree.h** - the version 1.0 tree, kept only as the benchmark baseline
- **src/PrerequisiteGraph.cpp** - prerequisite graph, topological sort, and cycle reporting
- **src/CourseCatalog.cpp** - CSV loading and validation, swaps in a new catalog only if the whole file loads
- **src/Benchmark.cpp** - option 4
- **src/InputUtils.cpp** - safe line and menu input
- **tests/test_main.cpp** - unit tests

## Built With

C++17 | STL | chrono | Make

## Course

CS 300 - Data Structures and Algorithms | Southern New Hampshire University
