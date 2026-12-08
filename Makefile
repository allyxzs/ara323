CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Isrc
SRC := $(filter-out src/main.cpp,$(wildcard src/*.cpp))
OBJ := $(SRC:.cpp=.o)

all: ara323

ara323: src/main.cpp $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ src/main.cpp $(OBJ)

ara323_tests: tests/test_main.cpp $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ tests/test_main.cpp $(OBJ)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

test: ara323_tests
	./ara323_tests

clean:
	rm -f ara323 ara323_tests $(OBJ)

.PHONY: all test clean
