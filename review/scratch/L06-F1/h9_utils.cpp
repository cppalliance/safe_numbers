// H9: abs_diff, div_ceil, next_multiple_of values on bounded types, on the inputs where no inner step leaves the domain
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/integer_utilities.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <cstdint>

using namespace boost::safe_numbers;
static long cases {}, failures {};

template <class T, class U>
static void run_unsigned(const char* name, const long n)
{
    for (long a {}; a <= n; ++a)
    {
        for (long b {}; b <= n; ++b)
        {
            const T x {sn::opaque(T {static_cast<U>(a)})}, y {sn::opaque(T {static_cast<U>(b)})};
            ++cases;
            const long ad {a > b ? a - b : b - a};
            if (static_cast<long>(static_cast<U>(abs_diff(x, y))) != ad) { ++failures; std::printf("VIOLATION: %s abs_diff(%ld, %ld)\n", name, a, b); }
            if (b != 0)
            {
                const long dc {(a + b - 1) / b};
                if (static_cast<long>(static_cast<U>(div_ceil(x, y))) != dc) { ++failures; std::printf("VIOLATION: %s div_ceil(%ld, %ld)\n", name, a, b); }
                if (dc * b <= n)
                {
                    if (static_cast<long>(static_cast<U>(next_multiple_of(x, y))) != dc * b) { ++failures; std::printf("VIOLATION: %s next_multiple_of(%ld, %ld)\n", name, a, b); }
                }
            }
        }
    }
}

template <class T, class U>
static void run_signed(const char* name, const long lo, const long hi)
{
    for (long a {lo}; a <= hi; ++a)
    {
        for (long b {lo}; b <= hi; ++b)
        {
            const long ad {a > b ? a - b : b - a};
            if (ad < lo || ad > hi) { continue; }
            const T x {sn::opaque(T {static_cast<U>(a)})}, y {sn::opaque(T {static_cast<U>(b)})};
            ++cases;
            if (static_cast<long>(static_cast<U>(abs_diff(x, y))) != ad) { ++failures; std::printf("VIOLATION: %s abs_diff(%ld, %ld)\n", name, a, b); }
        }
    }
}

int main()
{
    run_unsigned<bounded_uint<0U, 100U>, std::uint8_t>("bounded_uint<0,100>", 100);
    run_unsigned<bounded_uint<0U, 255U>, std::uint8_t>("bounded_uint<0,255>", 255);
    run_unsigned<bounded_uint<0U, 1000U>, std::uint16_t>("bounded_uint<0,1000>", 1000);
    run_unsigned<bounded_uint<0U, 70000U>, std::uint32_t>("bounded_uint<0,70000> (window)", 600);
    run_signed<bounded_int<-100, 100>, std::int8_t>("bounded_int<-100,100>", -100, 100);
    run_signed<bounded_int<-128, 127>, std::int8_t>("bounded_int<-128,127>", -128, 127);
    run_signed<bounded_int<-5, 300>, std::int16_t>("bounded_int<-5,300>", -5, 300);
    std::printf("cases=%ld failures=%ld\n", cases, failures);
    return failures ? 1 : 0;
}
