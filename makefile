CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra

all: string_calc

string_calc: string_calc.cpp
	$(CXX) $(CXXFLAGS) -o string_calc string_calc.cpp

clean:
	rm -f string_calc

