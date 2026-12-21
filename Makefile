CXXFLAGS ?= -O3 -std=c++17 -Wall -Wextra -pedantic
adaptaffix: src/main.cpp
	$(CXX) $(CXXFLAGS) $< -o $@
test: adaptaffix
	bash test.sh
.PHONY: test
