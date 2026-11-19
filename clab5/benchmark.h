// Две тестовые функции. Шаблоны: работают с любым вектором (std или со Stack Allocator).
#pragma once
#include <cstddef>

// Вариант а): сначала добавляем ВСЕ элементы, потом удаляем ВСЕ.
template <class Vec>
long long fill_then_clear(Vec& v, std::size_t n) {
    long long sum = 0;
    for (std::size_t i = 0; i < n; ++i) v.push_back(static_cast<int>(i));
    for (std::size_t i = 0; i < n; ++i) { sum += v.back(); v.pop_back(); }
    return sum;  // сумма нужна, чтобы компилятор не выкинул циклы
}

// Вариант б): чередуем. Добавили 2, удалили 1 (вектор растёт на 1 за итерацию).
// Просто "добавил-удалил" не подходит: вектор бы остался размера 1 и память не выделялась.
template <class Vec>
long long alternate(Vec& v, std::size_t n) {
    long long sum = 0;
    for (std::size_t i = 0; i < n; ++i) {
        v.push_back(static_cast<int>(i));
        v.push_back(static_cast<int>(i));
        sum += v.back();
        v.pop_back();
    }
    return sum;
}