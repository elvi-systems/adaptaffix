CXXFLAGS ?= -O3 -std=c++17 -Wall -Wextra -pedantic
all: aff2 collect
aff2: agreement.hpp main.cpp engine.hpp spans.hpp compact.hpp phrase.hpp journal.hpp
	$(CXX) $(CXXFLAGS) main.cpp -o $@
collect: collect.cpp
	$(CXX) $(CXXFLAGS) collect.cpp -o $@
test: all
	bash test.sh
.PHONY: all test
