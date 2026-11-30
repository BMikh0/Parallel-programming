#include <mpi.h>

#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <cmath>
#include <iomanip>

using namespace std;

const int STUDENT_NUMBER = 57;
const int MATRIX_SIZE = 4000;

// Умножение матрицы на вектор.
void multiply(const vector<double>& A, const vector<double>& x, vector<double>& y, int cols, int rows) {
    for (int i = 0; i < rows; ++i) {
        y[i] = 0.0;

        for (int j = 0; j < cols; ++j)
            y[i] += A[cols*i+j]*x[j];
    }
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    const int n = MATRIX_SIZE;

    // Количество строк для данного процесса.
    int localRows = (rank + 1)*n/size - rank*n/size;

    // Параметры для MPI_Scatterv.
    vector<int> sendCounts, sendDispls;

    // Параметры для MPI_Gatherv
    vector<int> recvCounts(size), recvDispls;

    // Вычисление параметров для MPI_Scatterv и MPI_Gather.
    if (rank == 0) {
        sendCounts.resize(size);
        sendDispls.resize(size);
        recvCounts.resize(size);
        recvDispls.resize(size);

        for (int i = 0; i < size; ++i) {
            int start = i*n/size;
            int end = (i + 1)*n/size;

            // Количество элементов матрицы для каждого процесса.
            sendCounts[i] = (end - start) * n;
            sendDispls[i] = start * n;

            // Количество элементов результирующего вектора.
            recvCounts[i] = end - start;
            recvDispls[i] = start;
        }    
    }
    

    // Данные процесса 0.
    vector<double> A;
    vector<double> x(n);
    vector<double> ySequential;
    vector<double> yParallel(n);

    // Локальные данные каждого процесса.
    vector<double> localA(localRows * n);
    vector<double> localY(localRows);

    double sequentialTime = 0.0;

    // Генерация исходных данных.
    if (rank == 0) {
        A.resize(n * n);
        ySequential.resize(n);

        // Заполнение матрицы и вектора случайными числами из [-1.0; 1.0).
        random_device rd;
        mt19937 gen(rd());
        uniform_real_distribution<double> uid(-1.0, 1.0);

        generate(A.begin(), A.end(), [&uid, &gen]() {
            return uid(gen);
        });

        generate(x.begin(), x.end(), [&uid, &gen]() {
            return uid(gen);
        });
    }


    // Последовательное вычисление.
    if (rank == 0) {
        double start = MPI_Wtime();

        multiply(A, x, ySequential, n, n);

        sequentialTime = MPI_Wtime() - start;
    }

    // Синхронизация перед параллельным вычислением.
    MPI_Barrier(MPI_COMM_WORLD);

    // Параллельное вычисление.
    double parallelStart = MPI_Wtime();

    // Распределение строк матрицы между процессами.
    MPI_Scatterv(rank == 0 ? A.data() : nullptr, sendCounts.data(), sendDispls.data(), MPI_DOUBLE,
        localA.data(), localRows * n, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    // Передача вектора x всем процессам.
    MPI_Bcast(x.data(), n, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    // Каждый процесс вычисляет свою часть результата.
    multiply(localA, x, localY, n, localRows);

    // Сбор результирующего вектора y на процессе 0.
    MPI_Gatherv(localY.data(), localRows, MPI_DOUBLE, rank == 0 ? yParallel.data() : nullptr,
        recvCounts.data(), recvDispls.data(), MPI_DOUBLE, 0, MPI_COMM_WORLD);

    double parallelTime = MPI_Wtime() - parallelStart;

    // Вычисление максимального времени среди всех процессов.
    double maxParallelTime = 0.0;
    MPI_Reduce(&parallelTime, &maxParallelTime, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    // Вывод результатов выполняется только процессом 0.
    if (rank == 0) {
        // Проверка совпадения последовательного и параллельного результатов.
        double maxError = 0.0;

        for (int i = 0; i < n; ++i)
            maxError = max(maxError, abs(ySequential[i] - yParallel[i]));

        double speedup = sequentialTime / maxParallelTime;

        cout << fixed << setprecision(6);

        cout << "Student number: " << STUDENT_NUMBER << '\n';
        cout << "MPI pattern: 7 - Collective operations\n";
        cout << "Task: Matrix-vector multiplication\n";
        cout << "Matrix size: " << n << " x " << n << '\n';
        cout << "Number of processes: " << size << '\n';

        cout << "----------------------------------------\n";

        cout << "Sequential result (first 5 elements):\n";

        for (int i = 0; i < min(n, 5); ++i) {
            cout << ySequential[i] << " ";
        }

        cout << "\n\nParallel result (first 5 elements):\n";

        for (int i = 0; i < min(n, 5); ++i) {
            cout << yParallel[i] << " ";
        }

        cout << "\n\n----------------------------------------\n";

        cout << "Maximum error: " << maxError << '\n';
        cout << "Results: " << (maxError < 1e-9 ? "CORRECT" : "INCORRECT") << '\n';

        cout << "----------------------------------------\n";

        cout << "Sequential time: " << sequentialTime << " sec\n";
        cout << "Parallel time: " << maxParallelTime << " sec\n";
        cout << "Speedup: " << speedup << "x\n";
    }

    MPI_Finalize();

    return 0;
}
