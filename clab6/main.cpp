#include <iostream>
#include <algorithm>

class A {
public:
    unsigned int x;
    unsigned int y;

    A(unsigned int x = 0, unsigned int y = 0) : x(x), y(y) {}
};

const A ONE(5, 9);

A operator+(const A& a, const A& b) {
    return A(std::max(a.x, b.y), std::min(a.y, b.x));
}

A operator-(const A& a, const A& b) {
    return A(std::min(a.x, b.y), std::max(a.y, b.x));
}

// ++x меняет сам объект
A& operator++(A& a) {
    a = a + ONE;
    return a;
}

// x-- меняет копию и возвращает её
A operator--(const A& a, int) {
    A copy = a;
    copy = copy - ONE;
    return copy;
}

template <typename T>
T sum(T value) {
    return value;
}

template <typename T, typename... Args>
T sum(T first, T second, Args... rest) {
    return sum(first + second, rest...);
}

std::ostream& operator<<(std::ostream& os, const A& a) {
    return os << "(" << a.x << ", " << a.y << ")";
}

int main() {
    A a(3, 7), b(10, 2);

    std::cout << "a = " << a << ", b = " << b << "\n";
    std::cout << "a + b = " << (a + b) << "\n";
    std::cout << "a - b = " << (a - b) << "\n\n";

    A p(4, 8);
    ++p;
    std::cout << "после ++p: p = " << p << "\n";

    A q(12, 2);
    A r = q--;
    std::cout << "q-- : q = " << q << " (не изменился), r = " << r << "\n\n";

    A d(2, 10), e(1, 4);
    std::cout << "sum(a) = " << sum(a) << "\n";
    std::cout << "sum(a, b) = " << sum(a, b) << "\n";
    std::cout << "sum(a, b, d) = " << sum(a, b, d) << "\n";
    std::cout << "sum(a, b, d, e, ONE) = " << sum(a, b, d, e, ONE) << "\n";
    std::cout << "sum(1,2,3,4,5) для int = " << sum(1, 2, 3, 4, 5) << "\n";

    return 0;
}