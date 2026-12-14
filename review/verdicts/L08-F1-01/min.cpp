// L08-F1-01 validator minimization. No harness headers.
// Violation: this TU does not compile with GCC 16, -std=c++26, x86-64 (std::simd backend).
// Where it builds, it checks one signed vector addition against literal values.
// Prints the backend; returns 1 on a wrong lane, 0 otherwise.

#include <boost/safe_numbers/simd.hpp>

#include <array>
#include <cstdint>
#include <cstdio>

int main()
{
    using namespace boost::safe_numbers;

#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
    std::puts("backend: std::simd");
#else
    std::puts("backend: array");
#endif

    const simd::vec<i32, 4> a {std::array<std::int32_t, 4> {1, -2, 3, -4}};
    const simd::vec<i32, 4> b {i32 {10}};
    const auto sum {a + b};

    const std::array<std::int32_t, 4> expected {11, 8, 13, 6};

    auto rc {0};
    for (int i {}; i < 4; ++i)
    {
        if (sum[i] != i32 {expected[static_cast<std::size_t>(i)]})
        {
            std::printf("VIOLATION: lane %d is wrong\n", i);
            rc = 1;
        }
    }

    return rc;
}
