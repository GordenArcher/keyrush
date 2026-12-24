CXX ?= c++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

SOURCES = src/main.cpp
HEADERS = $(shell find src -name '*.hpp')
TEST_BINARY = keyrush_tests

keyrush: $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) -Isrc $(SOURCES) -o keyrush

test: $(TEST_BINARY)
	./$(TEST_BINARY)

$(TEST_BINARY): tests/main.cpp $(shell find tests -name '*.hpp') $(HEADERS)
	$(CXX) $(CXXFLAGS) -Isrc -Itests tests/main.cpp -o $(TEST_BINARY)

clean:
	rm -f keyrush $(TEST_BINARY)

.PHONY: test clean
