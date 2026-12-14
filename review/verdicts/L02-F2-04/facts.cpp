// Independent arithmetic check of the finding's operands with cpp_int only (no library types).
#include <boost/multiprecision/cpp_int.hpp>
#include <iostream>

int main()
{
    using boost::multiprecision::cpp_int;
    const cpp_int umax {(cpp_int {1} << 128) - 1};
    const cpp_int smax {(cpp_int {1} << 127) - 1};

    // Cases 1 and 5: u128, a = b = 2^104
    {
        const cpp_int a {cpp_int {1} << 104};
        const cpp_int b {a};
        std::cout << "c1/c5: max/b = " << umax / b << " guard(a <= max/b) = " << (a <= umax / b)
                  << " product fits = " << (a * b <= umax) << "\n";
    }
    // Case 2: u128, v = max, ten = 10
    {
        const cpp_int v {umax};
        std::cout << "c2: max/10 = " << umax / 10 << " guard = " << (v <= umax / 10)
                  << " product fits = " << (v * 10 <= umax) << "\n";
    }
    // Case 3: a = 5, b = 2, c = 3
    {
        const cpp_int a {5};
        const cpp_int b {2};
        const cpp_int c {3};
        std::cout << "c3: a/b = " << a / b << " guard(a/b >= c) = " << (a / b >= c)
                  << " a - b*c = " << a - b * c << "\n";
    }
    // Case 4: i128, a = 2^126, b = 3
    {
        const cpp_int a {cpp_int {1} << 126};
        const cpp_int b {3};
        std::cout << "c4: max/b = " << smax / b << " a = " << a << " guard = " << (a <= smax / b)
                  << " product fits = " << (a * b <= smax) << "\n";
    }
    std::cout << "u128 max = " << umax << "\ni128 max = " << smax << "\n";
    return 0;
}
