CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra

all: calculator tests benchmark

calculator: main.cpp evaluator.cpp evaluator.hpp
	$(CXX) $(CXXFLAGS) main.cpp evaluator.cpp -o calculator

tests: tests.cpp evaluator.cpp evaluator.hpp
	$(CXX) $(CXXFLAGS) tests.cpp evaluator.cpp -o tests

benchmark: benchmark.cpp evaluator.cpp evaluator.hpp
	$(CXX) $(CXXFLAGS) benchmark.cpp evaluator.cpp -o benchmark

run: calculator
	./calculator

test: tests
	./tests

bench: benchmark
	./benchmark

clean:
	rm -f calculator tests benchmark benchmark_results.csv runtime_comparison.svg memory_comparison.svg
