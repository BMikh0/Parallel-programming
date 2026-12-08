#include "linpack.h"

#include <cmath>
#include <utility>

bool lu_factorize(std::vector<double>& A, int n, std::vector<int>& pivots)
{
    pivots.resize(n);

    for (int k = 0; k < n; ++k) {
        // Ищем максимальный по модулю элемент в текущем столбце.
        int pivot = k;
        double max_value = std::abs(A[k * n + k]);

        for (int i = k + 1; i < n; ++i) {
            const double value = std::abs(A[i * n + k]);
            if (value > max_value) {
                max_value = value;
                pivot = i;
            }
        }

        if (max_value == 0.0)
            return false;

        pivots[k] = pivot;

        // Переставляем строки матрицы.
        if (pivot != k) {
            for (int j = 0; j < n; ++j)
                std::swap(A[k * n + j], A[pivot * n + j]);
        }

        // Элементы ниже диагонали становятся множителями L.
        const double diagonal = A[k * n + k];

        for (int i = k + 1; i < n; ++i) {
            A[i * n + k] /= diagonal;
            const double multiplier = A[i * n + k];

            // Обновляем оставшуюся часть строки.
            for (int j = k + 1; j < n; ++j)
                A[i * n + j] -= multiplier * A[k * n + j];
        }
    }

    return true;
}

bool lu_solve(const std::vector<double>& LU, int n, const std::vector<int>& pivots, const std::vector<double>& b, std::vector<double>& x) {
    x = b;

    // 1. Применяем все перестановки к правой части: Pb.
    for (int k = 0; k < n; ++k) {
        if (pivots[k] != k)
            std::swap(x[k], x[pivots[k]]);
    }

    // 2. Прямой ход: решаем Ly = Pb.
    for (int k = 0; k < n; ++k) {
        for (int i = k + 1; i < n; ++i)
            x[i] -= LU[i * n + k] * x[k];
    }

    // 3. Обратный ход: решаем Ux = y.
    for (int i = n - 1; i >= 0; --i) {

        for (int j = i + 1; j < n; ++j)
            x[i] -= LU[i * n + j] * x[j];

        const double diagonal = LU[i * n + i];

        if (diagonal == 0.0 || !std::isfinite(diagonal))
            return false;

        x[i] /= diagonal;

        if (!std::isfinite(x[i]))
            return false;
    }

    return true;
}
