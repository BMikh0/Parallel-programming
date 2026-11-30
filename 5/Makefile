CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra
OMPFLAGS = -fopenmp

N = 10000000
THREADS = 4

TARGET = openmp_homework
SOURCE = main.cpp

.PHONY: all serial parallel full clean

all: serial parallel

serial:
	$(CXX) $(CXXFLAGS) $(SOURCE) -o $(TARGET)_serial

parallel:
	$(CXX) $(CXXFLAGS) $(OMPFLAGS) -DPARALLEL $(SOURCE) -o $(TARGET)_parallel

full: serial parallel
	./$(TARGET)_serial $(N)
	OMP_NUM_THREADS=$(THREADS) ./$(TARGET)_parallel $(N)

clean:
	rm -f $(TARGET)_serial $(TARGET)_parallel
