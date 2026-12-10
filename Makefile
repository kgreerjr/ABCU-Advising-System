# ABCU Advising Program 2.0 - Kenneth Greer Jr
# make        builds the program (abcu)
# make test   builds and runs the unit tests

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic

SHARED = src/CourseCatalog.cpp src/InputUtils.cpp src/PrerequisiteGraph.cpp

abcu: src/*.cpp src/*.h
	$(CXX) $(CXXFLAGS) -o abcu src/main.cpp src/Benchmark.cpp $(SHARED)

tests/run_tests: tests/test_main.cpp src/*.cpp src/*.h
	$(CXX) $(CXXFLAGS) -o tests/run_tests tests/test_main.cpp $(SHARED)

test: tests/run_tests
	./tests/run_tests

clean:
	rm -f abcu tests/run_tests

.PHONY: test clean
