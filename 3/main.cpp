#include <iostream>
#include <vector>
#include <algorithm>
#include <execution>
#include <random>
#include <chrono>
#include <string>
#include <iomanip>
#include <limits>

using namespace std;
using namespace chrono;

const int STUDENT_NUMBER = 57;
const int SEED = 20;

int main(int argc, char* argv[]) {
    // Размер массива можно передать аргументом командной строки.
    // Если аргумент не задан, используется 10 миллионов элементов.
    const size_t n = (argc > 1) ? stoull(argv[1]) : 10000000;

    vector<long long> a(n);

    // Заполнение массива случайными числами от -100 до 100.
    // Фиксированное значение SEED обеспечивает одинаковый набор чисел при каждом запуске.
    mt19937_64 gen(SEED);
    uniform_int_distribution<long long> uid(-100, 100);
    generate(a.begin(), a.end(), [&uid, &gen]() {
        return uid(gen);
    });

    // Последовательный подсчёт положительных элементов.
    auto start = steady_clock::now();

    auto serial_result = count_if(a.begin(), a.end(), [](long long x) {return x > 0;});

    auto end = steady_clock::now();
    auto serial_time = duration<double, milli>(end - start).count();

    // Настройка точности вывода вещественных чисел.
    cout << fixed << setprecision(6);

    cout << "\n----------------------------------------\n";
    cout << "Student number: " << STUDENT_NUMBER << '\n';
    cout << "Task: count positive elements, Parallel STL, long long (64 bits)\n";
    cout << "Array size: " << n << "\n\n";
    cout << "Serial result: " << serial_result << '\n';
    cout << "Serial time: " << serial_time << " ms\n";


#ifdef PARALLEL
    start = steady_clock::now();

    // Параллельный подсчёт положительных элементов массива с помощью Parallel STL.
    // execution::par задаёт политику параллельного выполнения алгоритма count_if.
    // Стандартный интерфейс Parallel STL не предоставляет возможности явно задать количество потоков.
    // Библиотека самостоятельно распределяет обработку элементов массива между потоками.
    // a.begin() и a.end() задают диапазон элементов массива, который нужно обработать.
    // Лямбда-функция [](long long x) { return x > 0; } проверяет каждый элемент:
    // возвращает true, если число положительное, и false в противном случае.
    // count_if подсчитывает количество элементов, для которых условие вернуло true.
    auto parallel_result = count_if(execution::par, a.begin(), a.end(), [](long long x) {return x > 0;});

    end = steady_clock::now();
    auto parallel_time = duration<double, milli>(end - start).count();

    cout << "\nParallel result: " << parallel_result << '\n';
    cout << "Parallel time: " << parallel_time << " ms\n";
    cout << "\nResults match: " << (parallel_result == serial_result ? "YES" : "NO") << "\n";

    cout << "Speedup: " << (parallel_time > 0.0 ? serial_time / parallel_time : numeric_limits<double>::infinity()) << "\n";
#endif
    cout << "----------------------------------------\n\n";

    return 0;
}
