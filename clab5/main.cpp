// Бенчмарк: std::vector со стандартным аллокатором и со StackAllocator.

// crtdbg работает только в MSVC. Макрос ДОЛЖЕН стоять до всех #include.
#ifdef _MSC_VER
  #define _CRTDBG_MAP_ALLOC   // в отчёте об утечках будут файл и строка
#endif

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#ifdef _MSC_VER
  #include <crtdbg.h>
#endif

#include "stack_allocator.h"






// Вариант а): сначала добавляем ВСЕ элементы, потом удаляем ВСЕ.
// Шаблон: компилятор сам сделает отдельную функцию под каждый тип вектора.
template <class Vec>
long long fill_then_clear(Vec& v, std::size_t n) {
    long long sum = 0;
    for (std::size_t i = 0; i < n; ++i) v.push_back(static_cast<int>(i));
    for (std::size_t i = 0; i < n; ++i) { sum += v.back(); v.pop_back(); }
    return sum;  // сумму возвращаем, чтобы компилятор не выкинул цикл
}

// Вариант б): чередуем - добавили 2, удалили 1 (вектор растёт на 1 за итерацию)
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

// Один тест + замер времени
double run(bool use_stack, bool alternating, std::size_t n, long long& sum) {
    auto t0 = std::chrono::steady_clock::now();

    if (use_stack) {
        StackArena arena(n * sizeof(int) * 6 + 1024);  // запаса хватит на все перевыделения
        StackAllocator<int> alloc(arena);
        std::vector<int, StackAllocator<int>> v(alloc);
        sum = alternating ? alternate(v, n) : fill_then_clear(v, n);
    } else {
        std::vector<int> v;
        sum = alternating ? alternate(v, n) : fill_then_clear(v, n);
    }

    return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
}

int main(int argc, char** argv) {
#ifdef _MSC_VER
    // При выходе crtdbg сам напечатает утечки в окно Output
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif

    // Один тест (для профайлера): app <std|stack> <a|b> <N>
    if (argc == 4) {
        bool use_stack   = std::strcmp(argv[1], "stack") == 0;
        bool alternating = std::strcmp(argv[2], "b") == 0;
        std::size_t n    = static_cast<std::size_t>(std::atof(argv[3]));
        long long sum = 0;
        double t = run(use_stack, alternating, n, sum);
        std::printf("%s %s N=%zu: %.3f s (sum=%lld)\n", argv[1], argv[2], n, t, sum);
        return 0;
    }

    // Без аргументов: вся таблица
    std::printf("%-12s %-8s %-10s %s\n", "N", "variant", "std, s", "stack, s");
    const std::size_t sizes[] = {100000, 1000000, 10000000, 100000000};
    for (std::size_t n : sizes) {
        for (int alt = 0; alt < 2; ++alt) {
            long long s1 = 0, s2 = 0;
            double t_std   = run(false, alt, n, s1);
            double t_stack = run(true,  alt, n, s2);
            std::printf("%-12zu %-8s %-10.3f %.3f\n", n, alt ? "b" : "a", t_std, t_stack);
        }
    }
    return 0;
}