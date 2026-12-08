#pragma once

#include <vector>

// LU-разложение с частичным выбором главного элемента.
// Матрица хранится построчно: A[i * n + j].
// Возвращает false, если обнаружен нулевой ведущий элемент.
bool lu_factorize(std::vector<double>& A, int n, std::vector<int>& pivots);

// Решение Ax=b по уже выполненному LU-разложению.
// A и pivots должны быть получены функцией lu_factorize.
// Результат записывается в x.
bool lu_solve(const std::vector<double>& LU, int n, const std::vector<int>& pivots, const std::vector<double>& b, std::vector<double>& x);
