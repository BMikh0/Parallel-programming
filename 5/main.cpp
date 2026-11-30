#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <limits>

#ifdef PARALLEL
#include <omp.h>
#endif

using namespace std;
using namespace chrono;

const int STUDENT_NUMBER = 57;
const int SEED = 20;

int main(int argc, char* argv[]) {
    // Размер массива задаётся аргументом командной строки.
    const size_t n = (argc > 1) ? stoull(argv[1]) : 10000000;

    vector<double> a(n);

    // Генерация массива случайных чисел с фиксированным SEED.
    mt19937 gen(SEED);
    uniform_real_distribution<double> uid(-1.0, 1.0);
    generate(a.begin(), a.end(), [&uid, &gen]() {
        return uid(gen);
    });

    // Последовательная версия
    double serial_sum = 0.0;

    auto start = steady_clock::now();

    for (size_t i = 0; i < n; i++)
        serial_sum += a[i];

    auto end = steady_clock::now();
    double serial_time = duration<double, milli>(end - start).count();

#ifdef PARALLEL

    // Параллельная версия с atomic
    double parallel_sum = 0.0;

    start = steady_clock::now();

    #pragma omp parallel for default(none) shared(a, n, parallel_sum)
    for (size_t i = 0; i < n; i++) {
        // Атомарное обновление общей суммы.
        // Параллельная версия может работать медленнее последовательной из-за накладных расходов
        // на создание потоков и синхронизацию при обновлении общей суммы.
        // Потоки конкурируют за доступ к одной переменной, поэтому atomic ограничивает параллелизм.
        #pragma omp atomic
        parallel_sum += a[i];
    }

    end = steady_clock::now();
    double parallel_time = duration<double, milli>(end - start).count();

    // Проверка совпадения последовательного и параллельного результатов.
    bool correct = abs(serial_sum - parallel_sum) <
                   1e-9 * max(1.0, abs(serial_sum));

    cout << fixed << setprecision(6);

    cout << "----------------------------------------\n";
    cout << "Student number: " << STUDENT_NUMBER << '\n';
    cout << "Variant: 9 (atomic + sum)\n";
    cout << "Array size: " << n << "\n";
    cout << "Threads: " << omp_get_max_threads() << "\n\n";

    cout << "Serial sum:   " << serial_sum << "\n";
    cout << "Parallel sum: " << parallel_sum << "\n";
    cout << "Results match: " << (correct ? "YES" : "NO") << "\n\n";

    cout << "Serial time:   " << serial_time << " ms\n";
    cout << "Parallel time: " << parallel_time << " ms\n";
    cout << "Speedup: " << (parallel_time > 0.0 ? serial_time / parallel_time : numeric_limits<double>::infinity()) << "\n";
    cout << "----------------------------------------\n";

#else

    cout << fixed << setprecision(6);

    cout << "----------------------------------------\n";
    cout << "Student number: " << STUDENT_NUMBER << '\n';
    cout << "Variant: 9 (atomic + sum)\n";
    cout << "Array size: " << n << "\n";
    cout << "Serial sum: " << serial_sum << "\n";
    cout << "Serial time: " << serial_time << " ms\n";
    cout << "----------------------------------------\n";

#endif

    return 0;
}
