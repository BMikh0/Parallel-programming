#include "linpack.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

struct Options {
    int repeats = 5;
    double cores = 0.0;
    double ghz = 0.0;
    double flops_per_cycle = 0.0;
    std::vector<int> sizes = {128, 256, 384, 512};
};

bool parse_options(int argc, char* argv[], Options& options)
{
    bool custom_sizes = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];

        if (arg == "--repeats" && i + 1 < argc) {
            options.repeats = std::stoi(argv[++i]);
            if (options.repeats < 1)
                return false;
        } else if (arg == "--cores" && i + 1 < argc) {
            options.cores = std::stod(argv[++i]);
        } else if (arg == "--ghz" && i + 1 < argc) {
            options.ghz = std::stod(argv[++i]);
        } else if (arg == "--flops-per-cycle" && i + 1 < argc) {
            options.flops_per_cycle = std::stod(argv[++i]);
        } else if (!arg.empty() && arg[0] != '-') {
            const int n = std::stoi(arg);

            if (n < 2)
                return false;

            if (!custom_sizes) {
                options.sizes.clear();
                custom_sizes = true;
            }

            options.sizes.push_back(n);

        } else {
            return false;
        }
    }

    return true;
}

void generate_system(int n,
                     std::vector<double>& A,
                     std::vector<double>& b)
{
    static std::mt19937_64 generator(20261208);
    static std::uniform_real_distribution<double> distribution(-1.0, 1.0);

    A.resize(static_cast<std::size_t>(n) * n);
    b.assign(n, 0.0);

    // Плотная матрица со случайными элементами.
    for (double& value : A)
        value = distribution(generator);

    // Известное точное решение: x = (1, 1, ..., 1)^T.
    // Поэтому b = A*x, то есть b[i] равен сумме строки A.
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j)
            b[i] += A[i * n + j];
    }
}

double residual(const std::vector<double>& A,
                const std::vector<double>& b,
                const std::vector<double>& x,
                int n)
{
    double norm_r = 0.0;
    double norm_A = 0.0;
    double norm_x = 0.0;
    double norm_b = 0.0;

    for (int i = 0; i < n; ++i) {
        double row_sum = 0.0;
        double ax = 0.0;

        for (int j = 0; j < n; ++j) {
            const double a = A[i * n + j];
            row_sum += std::abs(a);
            ax += a * x[j];
        }

        norm_A = std::max(norm_A, row_sum);
        norm_r = std::max(norm_r, std::abs(ax - b[i]));
        norm_b = std::max(norm_b, std::abs(b[i]));
        norm_x = std::max(norm_x, std::abs(x[i]));
    }

    const double denominator = norm_A * norm_x + norm_b;
    return denominator == 0.0 ? norm_r : norm_r / denominator;
}

double operation_count(int n)
{
    const double dn = static_cast<double>(n);
    // Оценка для LU-разложения и решения одной СЛАУ.
    return (2.0 / 3.0) * dn * dn * dn + 2.0 * dn * dn;
}

int main(int argc, char* argv[])
{
    Options options;

    if (!parse_options(argc, argv, options)) {
        std::cerr << "Usage: ./benchmark [--repeats R] [--cores C --ghz F --flops-per-cycle P] [N1 N2 ...]\n";
        return 1;
    }

    const bool have_peak = options.cores > 0.0 && options.ghz > 0.0 && options.flops_per_cycle > 0.0;
    const double peak_gflops = have_peak ? options.cores * options.ghz * options.flops_per_cycle : 0.0;

    std::ofstream csv("results.csv");
    if (!csv) {
        std::cerr << "Cannot create results.csv\n";
        return 1;
    }

    csv << "N,median_time_seconds,GFLOPS,residual,efficiency_percent\n";

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "LINPACK-like benchmark: LU with partial pivoting, double precision\n";
    std::cout << "Repeats: " << options.repeats << '\n';

    if (have_peak) {
        std::cout << "Theoretical peak: " << peak_gflops << " GFLOP/s\n";
    } else {
        std::cout << "Theoretical peak not supplied; efficiency will not be calculated.\n";
    }

    std::cout << "\n"
              << std::setw(8) << "N"
              << std::setw(16) << "Time, s"
              << std::setw(16) << "GFLOPS"
              << std::setw(16) << "Residual"
              << std::setw(16) << "Efficiency"
              << '\n';

    for (const int n : options.sizes) {
        if (n < 2) {
            std::cerr << "Skipping invalid size: " << n << '\n';
            continue;
        }

        const std::size_t elements = static_cast<std::size_t>(n) * n;
        if (elements > 250000000ULL) {
            std::cerr << "Skipping N=" << n << ": matrix is too large for this program.\n";
            continue;
        }

        std::vector<double> original_A;
        std::vector<double> original_b;
        generate_system(n, original_A, original_b);

        std::vector<double> A;
        std::vector<double> b;
        std::vector<double> x;
        std::vector<int> pivots;

        // Один прогревочный запуск, который не учитывается в измерениях.
        A = original_A;
        b = original_b;
        if (!lu_factorize(A, n, pivots) || !lu_solve(A, n, pivots, b, x)) {
            std::cerr << "Warm-up failed for N=" << n << '\n';
            continue;
        }

        std::vector<double> times;
        times.reserve(options.repeats);
        bool success = true;

        for (int run = 0; run < options.repeats; ++run) {
            // Копирование исходных данных выполняется до старта таймера.
            A = original_A;
            b = original_b;

            const auto start = std::chrono::steady_clock::now();

            const bool factor_ok = lu_factorize(A, n, pivots);
            const bool solve_ok = factor_ok && lu_solve(A, n, pivots, b, x);

            const auto finish = std::chrono::steady_clock::now();

            if (!solve_ok) {
                success = false;
                break;
            }

            const std::chrono::duration<double> elapsed = finish - start;
            times.push_back(elapsed.count());
        }

        if (!success || times.empty()) {
            std::cerr << "Calculation failed for N=" << n << '\n';
            continue;
        }

        std::sort(times.begin(), times.end());
        const double median_time = times[times.size() / 2];

        // Проверка точности выполняется после измерения времени.
        const double rel_residual = residual(original_A, original_b, x, n);
        const double gflops = operation_count(n) / median_time / 1.0e9;
        const double efficiency = have_peak ? 100.0 * gflops / peak_gflops : 0.0;

        std::cout << std::setw(8) << n
                  << std::setw(16) << median_time
                  << std::setw(16) << gflops
                  << std::setw(16) << rel_residual;

        if (have_peak)
            std::cout << std::setw(15) << efficiency << "%";
        else
            std::cout << std::setw(16) << "n/a";
        std::cout << '\n';

        csv << n << ','
            << std::setprecision(10) << median_time << ','
            << gflops << ','
            << rel_residual << ',';

        if (have_peak)
            csv << efficiency;
        csv << '\n';
    }

    std::cout << "\nResults saved to results.csv\n";
    return 0;
}
