CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra

N = 10000000

.PHONY: all serial parallel full clean

all: serial parallel

serial: main.cpp
	$(CXX) $(CXXFLAGS) main.cpp -o serial

parallel: main.cpp
	$(CXX) $(CXXFLAGS) -DPARALLEL main.cpp -o parallel -ltbb

full: all
	./serial $(N)
	./parallel $(N)

clean:
	rm -f serial parallel


