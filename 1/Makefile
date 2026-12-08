CXX = g++
CXXFLAGS = -O3 -march=native -std=c++17 -Wall -Wextra -pedantic

TARGET = benchmark
SOURCES = benchmark.cpp linpack.cpp
HEADERS = linpack.h

full: $(TARGET)
	./$(TARGET)

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $(TARGET)

clean:
	rm -f $(TARGET) results.csv

.PHONY: all clean full
