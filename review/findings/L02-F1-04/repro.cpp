// L02-F1-04: brace construction of u128 / i128 from a negative, fractional or out-of-range
// constant compiles and stores another value.
//
// -DSN_CASE=0  control: in-range brace constructions build and hold their value.
// -DSN_CASE=1  u128 {-1}     2  u128 {3.9}     3  u128 {1e40}     4  i128 {1e40}
// -DSN_CASE=5  u64 {-1}      6  u32 {3.9}      (64-bit and 32-bit twins: ill-formed, narrowing)
// run.sh builds every case. Cases 1 to 4 are expected not to build, as cases 5 and 6 do not;
// when one builds, the program prints the stored words and returns 1.

#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

namespace
{

int report(const char* expr, const char* meaning, const std::uint64_t high, const std::uint64_t low)
{
    std::printf("VIOLATION: %s compiles and holds high=0x%016llx low=0x%016llx (%s)\n", expr,
                static_cast<unsigned long long>(high), static_cast<unsigned long long>(low), meaning);
    return 1;
}

} // namespace

int main()
{
#if SN_CASE == 0
    const u128 a {5U};
    const i128 b {-5};
    const u64 c {5U};
    const auto ra {static_cast<boost::int128::uint128>(a)};
    const auto rb {static_cast<boost::int128::int128>(b)};
    if (ra.high != 0U || ra.low != 5U || rb.high != -1 || rb.low != UINT64_C(0xFFFFFFFFFFFFFFFB) ||
        static_cast<std::uint64_t>(c) != 5U)
    {
        std::printf("VIOLATION: control: an in-range brace construction holds a wrong value\n");
        return 1;
    }
    return 0;
#elif SN_CASE == 1
    const u128 x {-1};
    const auto r {static_cast<boost::int128::uint128>(x)};
    return report("u128 {-1}", r.high == UINT64_MAX && r.low == UINT64_MAX ? "2^128 - 1" : "another value", r.high, r.low);
#elif SN_CASE == 2
    const u128 x {3.9};
    const auto r {static_cast<boost::int128::uint128>(x)};
    return report("u128 {3.9}", r.high == 0U && r.low == 3U ? "3" : "another value", r.high, r.low);
#elif SN_CASE == 3
    const u128 x {1e40};
    const auto r {static_cast<boost::int128::uint128>(x)};
    return report("u128 {1e40}", r.high == UINT64_MAX && r.low == UINT64_MAX ? "2^128 - 1, not 10^40" : "not 10^40", r.high, r.low);
#elif SN_CASE == 4
    const i128 x {1e40};
    const auto r {static_cast<boost::int128::int128>(x)};
    return report("i128 {1e40}", r.high == INT64_MAX && r.low == UINT64_MAX ? "2^127 - 1, not 10^40" : "not 10^40",
                  static_cast<std::uint64_t>(r.high), r.low);
#elif SN_CASE == 5
    const u64 x {-1};
    return report("u64 {-1}", "control: expected ill-formed", 0U, static_cast<std::uint64_t>(x));
#else
    const u32 x {3.9};
    return report("u32 {3.9}", "control: expected ill-formed", 0U, static_cast<std::uint32_t>(x));
#endif
}
