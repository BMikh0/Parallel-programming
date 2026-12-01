#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <chrono>
#include <xmmintrin.h>
#include <limits>

using namespace std;
using namespace chrono;

const int STUDENT_NUMBER = 57;
const int VARIANT = ((STUDENT_NUMBER - 1) % 24) + 1;
const int SEED = 20;

int main(int argc, char* argv[]) {
    // The array size can be passed as a command-line argument.
    // If no argument is provided, 10 million elements are used by default.
    const size_t N = (argc > 1) ? stoull(argv[1]) : 10000000;
    // Allocate 3 extra elements for alignment.
    vector<float> a(N + 3), b(N + 3);
    vector<float> scalar(N + 3), simd(N + 3);

    // Calculate the offset required for 16-byte alignment.
    // offset stores the number of bytes that must be added to addr to achieve 16-byte alignment.
    // offset / sizeof(float) determines the number of float elements to skip.
    // Works with different values of sizeof(float), not only sizeof(float) = 4.
    auto get_start = [](const vector<float>& v) {
        size_t addr = reinterpret_cast<size_t>(v.data());
        size_t offset = (16 - addr % 16) % 16;

        return offset / sizeof(float);
    };


    float* pa = a.data() + get_start(a);
    float* pb = b.data() + get_start(b);
    float* ps = scalar.data() + get_start(scalar);
    float* pv = simd.data() + get_start(simd);

    // Fill the arrays with random numbers from U([-1.0, 1.0)).
    // A fixed SEED ensures the same sequence of numbers on every run.
    mt19937 gen(SEED);
    uniform_real_distribution<float> uid(-1.0, 1.0);

    generate(pa, pa + N, [&uid, &gen]() {
        return uid(gen);
    });

    generate(pb, pb + N, [&uid, &gen]() {
        return uid(gen);
    });

    // Scalar computations.
    auto start = steady_clock::now();

    for (size_t i = 0; i < N; ++i) {
        ps[i] = pa[i] - pb[i];
    }

    auto end = steady_clock::now();
    double scalar_time = duration<double, milli>(end - start).count();

    // Computations using SSE.
    start = steady_clock::now();

    size_t i = 0;

    for (; i + 4 <= N; i += 4) {
         // Load four floats from memory into an SIMD register.
        __m128 va = _mm_load_ps(pa + i);

        // Load four floats from memory into an SIMD register.
        __m128 vb = _mm_load_ps(pb + i);

        // Subtract four pairs of numbers component-wise simultaneously.
        __m128 vc = _mm_sub_ps(va, vb);

        // Store four floats from the SIMD register into memory.
        _mm_store_ps(pv + i, vc);
    }

    // Process the remaining elements.
    for (; i < N; ++i) {
        pv[i] = pa[i] - pb[i];
    }

    end = steady_clock::now();
    double simd_time = duration<double, milli>(end - start).count();

    // Compare the results.
    float maxError = 0.0f;
    for (size_t i = 0; i < N; ++i)
        maxError = max(maxError, fabs(ps[i] - pv[i]));


    cout << fixed << setprecision(6);
    cout << "\n----------------------------------------\n";
    cout << "Student number: " << STUDENT_NUMBER << '\n';
    cout << "Variant: " << VARIANT << '\n';
    cout << "Instruction: _mm_sub_ps\n";
    cout << "Array size: " << N << "\n\n";

    cout << "First 10 scalar results:\n";
    for (size_t j = 0; j < min(N, size_t(10)); ++j) {
        cout << ps[j] << ' ';
    }

    cout << "\n\nFirst 10 SIMD results:\n";
    for (size_t j = 0; j < min(N, size_t(10)); ++j) {
        cout << pv[j] << ' ';
    }

    cout << "\n\nResults match: " << (maxError < 1e-7 ? "YES" : "NO") << "\n";
    cout << "Scalar time: " << scalar_time << " ms\n";
    cout << "SIMD time: " << simd_time << " ms\n";
    cout << "Speedup: " << (simd_time > 0.0 ? scalar_time / simd_time : numeric_limits<double>::infinity()) << "\n";
    cout << "----------------------------------------\n\n";

    return 0;
}
