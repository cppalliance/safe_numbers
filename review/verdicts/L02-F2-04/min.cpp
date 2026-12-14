// L02-F2-04, minimized by the validator. No harness headers.
//
// The multiplication below sits behind its own overflow test. With the constant operands the
// test is false, so the multiplication is never executed and the function returns the maximum.
// Expected (C.CA.EXEMPT.1): builds with -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT.
// Observed at -O1 and -O2, GCC 16.2 and Apple Clang 21: build error "signed multiplication overflow".
// -DMIN_TWIN selects the i64 twin of the same source, which builds.
//
// Literal values: 2^126 = int128{2^62, 0}; i128 max = int128{INT64_MAX, UINT64_MAX};
// floor((2^127 - 1) / 3) = 56713727820156410577229101238628035242 < 2^126.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <limits>

using namespace boost::safe_numbers;

#ifdef MIN_TWIN
using safe_type = i64;
#  define MIN_A i64 {INT64_C(4611686018427387904)}
#  define MIN_B i64 {INT64_C(3)}
#  define MIN_MAX i64 {INT64_C(9223372036854775807)}
#else
using safe_type = i128;
#  define MIN_A i128 {boost::int128::int128 {INT64_C(4611686018427387904), UINT64_C(0)}}
#  define MIN_B i128 {boost::int128::int128 {INT64_C(0), UINT64_C(3)}}
#  define MIN_MAX i128 {boost::int128::int128 {INT64_C(9223372036854775807), UINT64_C(18446744073709551615)}}
#endif

[[gnu::noinline]] safe_type guarded()
{
    const auto a {MIN_A};
    const auto b {MIN_B};
    auto r {std::numeric_limits<safe_type>::max()};
    if (a <= std::numeric_limits<safe_type>::max() / b)
    {
        r = a * b; // not executed: the guard is false for these operands
    }
    return r;
}

int main()
{
    try
    {
        if (guarded() == MIN_MAX)
        {
            std::puts("ok: no exception, result is the maximum, the multiplication was not executed");
            return 0;
        }
        std::puts("unexpected value");
        return 2;
    }
    catch (const std::exception& e)
    {
        std::printf("unexpected exception: %s\n", e.what());
        return 2;
    }
}
