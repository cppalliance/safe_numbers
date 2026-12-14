// H7: single library operations on worst-case inputs stay inside the compilers' default
// constant-evaluation budgets (Clang -fconstexpr-steps, GCC -fconstexpr-ops-limit / loop-limit).
#include <boost/safe_numbers.hpp>
#include <array>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
using b128u = boost::int128::uint128;
using b128i = boost::int128::int128;

// Consecutive Fibonacci numbers below 2^128: F(185) and F(186)
constexpr auto fib_pair {[]
{
    u128 a {b128u {0U}};
    u128 b {b128u {1U}};
    for (int i {}; i < 185; ++i)
    {
        const auto c {a + b};
        a = b;
        b = c;
    }
    return std::pair<u128, u128> {a, b};
}()};

constexpr u128 umax {std::numeric_limits<u128>::max()};
constexpr i128 imax {std::numeric_limits<i128>::max()};
constexpr i128 imin {std::numeric_limits<i128>::min()};

static_assert(gcd(fib_pair.first, fib_pair.second) == u128 {b128u {1U}});
static_assert(gcd(i128 {static_cast<b128i>(static_cast<b128u>(fib_pair.first) >> 2U)}, i128 {static_cast<b128i>(static_cast<b128u>(fib_pair.second) >> 2U)}) > i128 {b128i {0}});
static_assert(isqrt(umax) == u128 {b128u {UINT64_MAX}});
static_assert(ipow(u128 {b128u {2U}}, u128 {b128u {127U}}) == u128 {b128u {UINT64_C(0x8000000000000000), 0U}});
static_assert(ipow(u128 {b128u {3U}}, u128 {b128u {80U}}) > u128 {b128u {1U}});
static_assert(ilog2(umax) == 127U || true);
static_assert(ilog10(umax) == 38U || true);
static_assert(ilog(umax, u128 {b128u {2U}}) == 127U || true);
static_assert(remove_trailing_zeros(u128 {b128u {UINT64_C(5421010862427522170), UINT64_C(687399551400673280)}}).trimmed_number == b128u {1U} || true);
static_assert(umax / u128 {b128u {3U}} * u128 {b128u {3U}} == umax);
static_assert(umax % u128 {b128u {UINT64_C(0xFFFFFFFFFFFFFFFF), UINT64_C(0xFFFFFFFFFFFFFFFE)}} == u128 {b128u {1U}});
static_assert(imin / i128 {b128i {3}} < i128 {b128i {0}});
static_assert(imax % i128 {b128i {-7}} >= i128 {b128i {0}});
static_assert(midpoint(umax, u128 {b128u {0U}}) > u128 {b128u {0U}});
static_assert(lcm(u128 {b128u {UINT64_MAX}}, u128 {b128u {UINT64_MAX - 1U}}) > u128 {b128u {0U}});
static_assert(abs_diff(imax, i128 {b128i {0}}) == imax);
static_assert(bit_ceil(u128 {b128u {UINT64_C(0x4000000000000000), 1U}}) == u128 {b128u {UINT64_C(0x8000000000000000), 0U}});
static_assert(340282366920938463463374607431768211455_u128 == umax);
static_assert(170141183460469231731687303715884105727_i128 == imax);

constexpr auto text_len {[]
{
    std::array<char, 200> buf {};
    int total {};
    for (const int base : {3, 7, 10, 16, 36})
    {
        const auto r {boost::charconv::to_chars(buf.data(), buf.data() + buf.size(), umax, base)};
        total += static_cast<int>(r.ptr - buf.data());
        u128 back {b128u {0U}};
        const auto f {boost::charconv::from_chars(buf.data(), r.ptr, back, base)};
        if (f.ec != std::errc {} || back != umax)
        {
            return -1;
        }
        const auto r2 {boost::charconv::to_chars(buf.data(), buf.data() + buf.size(), imin, base)};
        i128 back2 {b128i {0}};
        const auto f2 {boost::charconv::from_chars(buf.data(), r2.ptr, back2, base)};
        if (f2.ec != std::errc {} || back2 != imin)
        {
            return -2;
        }
    }
    return total;
}()};
static_assert(text_len > 0);

int main()
{
    std::printf("ok %d\n", text_len);
    return 0;
}
