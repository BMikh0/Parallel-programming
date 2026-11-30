CXX = mpic++
CXXFLAGS = -O2 -std=c++17 -Wall -Wextra

TARGET = mpi_homework
K = 2

.PHONY: full clean

$(TARGET): main.cpp
	$(CXX) $(CXXFLAGS) main.cpp -o $(TARGET)

full: $(TARGET)
	mpirun -np $(K) ./$(TARGET)

clean:
	rm -f $(TARGET)

