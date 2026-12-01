CXX = g++
CXXFLAGS = -O2 -std=c++17 -msse2

TARGET = intrinsics_homework
SOURCE = main.cpp

N = 10000000

.PHONY: all build run full clean

all: full

build: $(TARGET)

$(TARGET): $(SOURCE)
	$(CXX) $(CXXFLAGS) $(SOURCE) -o $(TARGET)

run: $(TARGET)
	./$(TARGET) $(N)

full: build run

clean:
	rm -f $(TARGET)

