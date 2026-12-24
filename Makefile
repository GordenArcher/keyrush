CXX ?= c++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

keyrush: main.cpp words.hpp
	$(CXX) $(CXXFLAGS) main.cpp -o keyrush

clean:
	rm -f keyrush