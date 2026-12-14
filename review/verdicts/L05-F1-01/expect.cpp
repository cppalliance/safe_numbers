// Independent reference for L05-F1-01: wrap(R) of six i64 products, cpp_int only.
// No safe_numbers header is included.

#include <boost/multiprecision/cpp_int.hpp>
#include <iostream>

using boost::multiprecision::cpp_int;

// Reduces r modulo 2^64 into [-2^63, 2^63)
auto wrap_i64(const cpp_int& r) -> cpp_int
{
    const cpp_int two_64 {cpp_int {1} << 64};
    const cpp_int two_63 {cpp_int {1} << 63};

    cpp_int m {r % two_64};
    if (m < 0)
    {
        m += two_64;
    }
    if (m >= two_63)
    {
        m -= two_64;
    }

    return m;
}

int main()
{
    const cpp_int max {(cpp_int {1} << 63) - 1};
    const cpp_int min {-(cpp_int {1} << 63)};

    const cpp_int inputs[6][2] {
        {max, 2},
        {min, -1},
        {cpp_int {"3037000500"}, cpp_int {"3037000500"}},
        {cpp_int {"-3037000500"}, cpp_int {"3037000500"}},
        {max, max},
        {min, 3},
    };

    for (const auto& in : inputs)
    {
        const cpp_int r {in[0] * in[1]};
        const auto in_range {r >= min && r <= max};
        std::cout << in[0] << " * " << in[1] << " : R = " << r
                  << (in_range ? " (representable)" : (r > max ? " (overflow)" : " (underflow)"))
                  << ", wrap(R) = " << wrap_i64(r) << '\n';
    }

    return 0;
}
