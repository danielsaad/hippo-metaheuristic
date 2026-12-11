CXX = g++
CXXFLAGS = -std=c++23 -Wall -Wextra -O3 -march=native -flto -fno-math-errno -MMD -MP
# CXXFLAGS = -std=c++23 -Wall -Wextra -g -MMD -MP
INCLUDES = -Isrc -Ithird_party/thread-pool/include  -Ithird_party/argparse/include -Ithird_party/rapidcsv/src
GTEST_DIR = third_party/googletest/googletest
GTEST_INCLUDES = -isystem $(GTEST_DIR)/include -I$(GTEST_DIR)

SRC_DIR = src
APP_DIR = apps
TEST_DIR = test
OBJ_DIR = build/obj
BIN_DIR = bin
TEST_BIN_DIR = build/test
GTEST_OBJ_DIR = build/obj/gtest

# Recursive source discovery
SRC = $(shell find $(SRC_DIR) -name '*.cpp')
OBJ = $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(SRC))

APP_SRC = $(shell find $(APP_DIR) -name '*.cpp')
APPS = $(patsubst $(APP_DIR)/%.cpp,$(BIN_DIR)/%,$(APP_SRC))

TEST_SRC = $(shell find $(TEST_DIR) -name '*.cpp')
TESTS = $(patsubst $(TEST_DIR)/%.cpp,$(TEST_BIN_DIR)/%,$(TEST_SRC))

GTEST_OBJ = $(GTEST_OBJ_DIR)/gtest-all.o $(GTEST_OBJ_DIR)/gtest_main.o

.PHONY: all test clean

all: $(APPS)

# Build executables
$(BIN_DIR)/%: $(APP_DIR)/%.cpp $(OBJ)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $^ -o $@

# Build vendored GoogleTest
$(GTEST_OBJ_DIR)/gtest-all.o: $(GTEST_DIR)/src/gtest-all.cc
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -pthread $(GTEST_INCLUDES) -c $< -o $@

$(GTEST_OBJ_DIR)/gtest_main.o: $(GTEST_DIR)/src/gtest_main.cc
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -pthread $(GTEST_INCLUDES) -c $< -o $@

# Build and run GoogleTest unit tests
$(TEST_BIN_DIR)/%: $(TEST_DIR)/%.cpp $(OBJ) $(GTEST_OBJ)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -pthread $(INCLUDES) $(GTEST_INCLUDES) $^ -o $@

test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

# Compile source files (preserve subdirectories)
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -rf build

-include $(OBJ:.o=.d)
