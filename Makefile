## define compiler
# CXX = g++

FLAG = -Wall -I ${INCLUDE} -I ${SRC_DIR} -MMD

## Output binaries
TARGET = my-cache-simulator
TEST_TARGET = test.out

## Directory structure
OBJ_DIR = obj
SRC_DIR = cache_sim
TEST_DIR = tests

## Find source files
SRC = $(shell find $(SRC_DIR) -type f -name "*.cpp")
TEST = $(shell find tests -type f -name "*.cpp") third_party/catch2/catch_amalgamated.cpp

## Generate object file paths
SRC_OBJ = $(SRC:%.cpp=$(OBJ_DIR)/%.o)
TEST_OBJ = $(TEST:%.cpp=$(OBJ_DIR)/%.o)


INCLUDE = third_party		# Include directory for third-party libraries

## Include dependency files
-include $(SRC_OBJ:.o=.d)  	# Include main program dependencies
-include $(TEST_OBJ:.o=.d) 	# Include test program dependencies

## Main target rule
$(TARGET): $(SRC_OBJ)
	g++ -o $@ $^

## Test target rule - excludes main.o from the build
$(TEST_TARGET): $(TEST_OBJ) $(filter-out $(OBJ_DIR)/$(SRC_DIR)/main.o, $(SRC_OBJ))
	g++ -o $@ $^

## Generic rule for building object files
$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@) &&\
	g++ -o $@ -c $< ${FLAG}

## Phony targets
.PHONY: clean test all

all: $(TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -rf $(OBJ_DIR) $(TARGET) $(TEST_TARGET)