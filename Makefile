###############################################################################
# Compiler & Flags
###############################################################################
CXX      = g++
CXXFLAGS = -O3 -std=gnu++20 -pthread -Wall -Wextra -Wpedantic -Iinc

###############################################################################
# Source Files
###############################################################################
MAIN_SRC = main.cpp \
           src/cli.cpp \
           src/benchmark.cpp

MAIN_OBJ = $(addprefix build/,$(notdir $(MAIN_SRC:.cpp=.o)))

# Extra Credit Test Source
TEST_CV_SRC = src/test_no_spurious.cpp
TEST_CV_BIN = build/test_no_spurious

###############################################################################
# Top-level targets
###############################################################################
all: build finalproject test_cv

# Build only main executable
final_project: finalproject

# Build only tests
tests: test_cv

###############################################################################
# Build directory
###############################################################################
build:
	mkdir -p build

###############################################################################
# Main executable
###############################################################################
finalproject: $(MAIN_OBJ)
	$(CXX) $(CXXFLAGS) -o finalproject $(MAIN_OBJ)

###############################################################################
# Object file build rules
###############################################################################
# Rule for root-level .cpp files (main.cpp)
build/%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Rule for src directory .cpp files
build/%.o: src/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

###############################################################################
# Extra Credit Test: No-Spurious-Wakeup Condition Variable
###############################################################################
TEST_CV_SRC = src/test_no_spurious.cpp
TEST_CV_BIN = cv_test

test_cv: $(TEST_CV_SRC) inc/no_spurious_cv.hpp | build
	$(CXX) $(CXXFLAGS) $(TEST_CV_SRC) -o $(TEST_CV_BIN)


###############################################################################
# Clean
###############################################################################
clean:
	rm -rf build cv_test finalproject

###############################################################################
# Convenience targets
###############################################################################
.PHONY: all clean final_project tests test_cv
