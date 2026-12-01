CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g
SRC = src/main.cpp src/core/parser.cpp src/modes/calculator.cpp
OBJ = $(SRC:src/%.cpp=build/%.o)
TARGET = build/calc

$(TARGET): $(OBJ)
	$(CXX) $(OBJ) -o $@

build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf build

.PHONY: clean