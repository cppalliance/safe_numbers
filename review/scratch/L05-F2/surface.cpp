// Every public integer facility on the policy forms (sat_, strict_, handler), value compared with the default type.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/random.hpp>
#include "oracle/opaque.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <format>
#include <functional>
#include <limits>
#include <numeric>
#include <random>
#include <sstream>
#include <unordered_set>
#include <vector>

using namespace boost::safe_numbers;

struct wrap_h
{
    template <typename T>
    constexpr auto on_error(error_kind, T v, const char*) const noexcept -> T { return v; }
};

int g_bad {0};
#define CHECK(c) do { if (!(c)) { ++g_bad; std::printf("VIOLATION: %s [%s] line %d\n", #c, name, __LINE__); } } while (0)

template <typename T, typename D>
void common(const char* name)
{
    using b = typename T::basis_type;
    const auto raw {sn::opaque(static_cast<b>(42))};
    const T x {raw};
    const D d {raw};
    // limits
    CHECK(static_cast<b>(std::numeric_limits<T>::max()) == std::numeric_limits<b>::max());
    CHECK(static_cast<b>(std::numeric_limits<T>::min()) == std::numeric_limits<b>::min());
    CHECK(static_cast<b>(std::numeric_limits<T>::lowest()) == std::numeric_limits<b>::lowest());
    CHECK(std::numeric_limits<T>::digits == std::numeric_limits<b>::digits);
    CHECK(std::numeric_limits<T>::is_signed == std::numeric_limits<b>::is_signed);
    // hash
    CHECK(std::hash<T> {}(x) == std::hash<D> {}(d));
    std::unordered_set<T> set {x, x};
    CHECK(set.size() == 1U);
    // stream
    {
        std::ostringstream os;
        os << x;
        std::ostringstream od;
        od << d;
        CHECK(os.str() == od.str());
        std::istringstream is {"17"};
        T y {};
        is >> y;
        CHECK(static_cast<b>(y) == static_cast<b>(17) && !is.fail());
    }
    // format
    CHECK(std::format("{}", x) == std::format("{}", d));
    CHECK(std::format("{:>6}", x) == std::format("{:>6}", d));
    // charconv
    {
        char buf[64] {};
        const auto r {boost::charconv::to_chars(buf, buf + sizeof(buf), x)};
        CHECK(r.ec == std::errc {});
        T y {};
        const auto f {boost::charconv::from_chars(buf, r.ptr, y)};
        CHECK(f.ec == std::errc {} && y == x);
    }
    // algorithms
    {
        std::vector<T> v {T {static_cast<b>(3)}, T {static_cast<b>(1)}, T {static_cast<b>(2)}};
        std::sort(v.begin(), v.end());
        CHECK(static_cast<b>(v[0]) == static_cast<b>(1));
        CHECK(static_cast<b>(std::accumulate(v.begin(), v.end(), T {})) == static_cast<b>(6));
        CHECK(static_cast<b>(std::max(v[0], v[2])) == static_cast<b>(3));
        CHECK(static_cast<b>(std::clamp(x, v[0], v[2])) == static_cast<b>(3));
        CHECK(static_cast<b>(std::plus<> {}(v[0], v[1])) == static_cast<b>(3));
        std::iota(v.begin(), v.end(), T {static_cast<b>(5)});
        CHECK(static_cast<b>(v[2]) == static_cast<b>(7));
    }
    // numeric
    CHECK(static_cast<b>(gcd(T {static_cast<b>(12)}, T {static_cast<b>(18)})) == static_cast<b>(6));
    CHECK(static_cast<b>(lcm(T {static_cast<b>(4)}, T {static_cast<b>(6)})) == static_cast<b>(12));
    CHECK(static_cast<b>(midpoint(T {static_cast<b>(1)}, T {static_cast<b>(4)})) == static_cast<b>(2));
    CHECK(static_cast<b>(abs_diff(T {static_cast<b>(3)}, T {static_cast<b>(10)})) == static_cast<b>(7));
    // random
    {
        std::mt19937_64 gen {12345};
        boost::random::uniform_int_distribution<T> dist {T {static_cast<b>(5)}, T {static_cast<b>(9)}};
        for (int i {0}; i < 200; ++i)
        {
            const auto r {dist(gen)};
            CHECK(r >= T {static_cast<b>(5)} && r <= T {static_cast<b>(9)});
        }
    }
    // byte conversions (i128 excluded: L02-F1-01)
#ifndef SEL_I128
    {
        const auto be {to_be_bytes(x)};
        CHECK(from_be_bytes<T>(std::span<const std::byte, sizeof(b)> {be}) == x);
        CHECK(from_le(to_le(x)) == x);
    }
#endif
}

template <typename T, typename D>
void unsigned_only(const char* name)
{
    using b = typename T::basis_type;
    const T x {sn::opaque(static_cast<b>(40))};
    CHECK(static_cast<b>(bit_ceil(x)) == static_cast<b>(64));
    CHECK(static_cast<b>(bit_floor(x)) == static_cast<b>(32));
    CHECK(popcount(x) == 2);
    CHECK(has_single_bit(T {static_cast<b>(64)}));
    CHECK(static_cast<b>(rotl(x, 1)) == static_cast<b>(80));
    CHECK(static_cast<b>(isqrt(x)) == static_cast<b>(6));
    CHECK(ilog2(x) == 5);
    CHECK(ilog10(x) == 1);
    CHECK(ilog(x, T {static_cast<b>(3)}) == 3);
    CHECK(static_cast<b>(ipow(T {static_cast<b>(3)}, T {static_cast<b>(4)})) == static_cast<b>(81));
    CHECK(static_cast<b>(div_ceil(x, T {static_cast<b>(7)})) == static_cast<b>(6));
    CHECK(static_cast<b>(next_multiple_of(x, T {static_cast<b>(7)})) == static_cast<b>(42));
    CHECK(is_power_2(T {static_cast<b>(64)}) && !is_power_10(x));
    CHECK(static_cast<b>(remove_trailing_zeros(x).trimmed_number) == static_cast<b>(4));
    CHECK(static_cast<b>(byteswap(byteswap(x))) == static_cast<b>(40));
    CHECK(static_cast<b>(bitswap(bitswap(x))) == static_cast<b>(40));
    CHECK(static_cast<b>(~(~x)) == static_cast<b>(40));
    CHECK(static_cast<b>((x & T {static_cast<b>(8)}) | (x ^ x)) == static_cast<b>(8));
}

int main()
{
#define RUN_U(X) common<X, X>(#X); unsigned_only<X, X>(#X); common<sat_##X, X>("sat_" #X); common<strict_##X, X>("strict_" #X); common<basic_##X<wrap_h>, X>("wrap_" #X); \
                 unsigned_only<sat_##X, X>("sat_" #X); unsigned_only<strict_##X, X>("strict_" #X); unsigned_only<basic_##X<wrap_h>, X>("wrap_" #X);
#define RUN_S(X) common<X, X>(#X); common<sat_##X, X>("sat_" #X); common<strict_##X, X>("strict_" #X); common<basic_##X<wrap_h>, X>("wrap_" #X);
#ifdef SEL_U8
    RUN_U(u8)
#endif
#ifdef SEL_U32
    RUN_U(u32)
#endif
#ifdef SEL_U64
    RUN_U(u64)
#endif
#ifdef SEL_U128
    RUN_U(u128)
#endif
#ifdef SEL_I8
    RUN_S(i8)
#endif
#ifdef SEL_I32
    RUN_S(i32)
#endif
#ifdef SEL_I64
    RUN_S(i64)
#endif
#ifdef SEL_I128
    RUN_S(i128)
#endif
    std::printf("bad=%d\n", g_bad);
    return g_bad != 0;
}
