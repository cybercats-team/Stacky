CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -pthread
LDFLAGS  := -lgmock_main -lgmock -lgtest -pthread

INC_DIR  := .
TEST_DIR := StackyTests
BUILD    := build

# Find all source files (excluding main.cpp if your app has one)
TESTS    := $(wildcard $(TEST_DIR)/*.cpp)
TARGET   := $(BUILD)/run_tests

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(TESTS)
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -I$(INC_DIR) $^ -o $@ $(LDFLAGS)

test: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD)