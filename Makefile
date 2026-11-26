CXX ?= g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude
CORE = src/Domain.cpp src/DispatchCenter.cpp src/Persistence.cpp src/Performance.cpp
.PHONY: all test benchmark clean
all: dispatch

dispatch: $(CORE) src/Application.cpp src/main.cpp $(wildcard include/*.h)
	$(CXX) $(CXXFLAGS) $(CORE) src/Application.cpp src/main.cpp -o dispatch

tests_runner: $(CORE) tests/test_main.cpp $(wildcard include/*.h)
	$(CXX) $(CXXFLAGS) $(CORE) tests/test_main.cpp -o tests_runner

test: tests_runner
	./tests_runner

benchmark: dispatch
	./dispatch --benchmark evidence

clean:
	rm -f dispatch tests_runner
