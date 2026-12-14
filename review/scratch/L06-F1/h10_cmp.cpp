// H10: comparisons of bounded types (all bases) against cpp_int; __int128 conversion targets
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/limits.hpp>
#include "oracle/adapt.hpp"
#include "oracle/edge_values.hpp"
#include "oracle/opaque.hpp"
#include <algorithm>
#include <cstdio>
#include <vector>

using namespace boost::safe_numbers;
using big = boost::multiprecision::cpp_int;
namespace so = sn::oracle;
using boost::int128::uint128;
using boost::int128::int128;

static long cases {}, failures {};

template <class U>
static U build_u(const big& z)
{
    if constexpr (std::is_integral_v<U>) { return static_cast<U>(z); }
    else
    {
        const big u {z < 0 ? big {z + (big {1} << 128)} : z};
        const auto lo {static_cast<std::uint64_t>(u & big {UINT64_MAX})};
        const auto hi {static_cast<std::uint64_t>(u >> 64)};
        if constexpr (std::numeric_limits<U>::is_signed) { return U {static_cast<std::int64_t>(hi), lo}; }
        else { return U {hi, lo}; }
    }
}

static big from_builtin(const unsigned __int128 v) { return (big {static_cast<std::uint64_t>(v >> 64)} << 64) + big {static_cast<std::uint64_t>(v)}; }
static big from_builtin(const __int128 v)
{
    big r {from_builtin(static_cast<unsigned __int128>(v))};
    if (v < 0) { r -= big {1} << 128; }
    return r;
}

template <class T>
static void sweep(const char* name, const big& lo, const big& hi)
{
    using U = typename T::basis_type::basis_type;
    const int bits {static_cast<int>(sizeof(U) * 8)};
    std::vector<big> vals {sn::edges::int_edges_z(bits, std::numeric_limits<U>::is_signed)};
    for (int d {-2}; d <= 2; ++d) { vals.push_back(lo + d); vals.push_back(hi + d); }
    std::vector<big> in;
    for (const auto& z : vals) { if (z >= lo && z <= hi) { in.push_back(z); } }
    std::vector<T> objs;
    for (const auto& z : in) { objs.push_back(sn::opaque(T {build_u<U>(z)})); }
    for (std::size_t i {}; i < in.size(); ++i)
    {
        // builtin 128-bit targets
        using wide_t = std::conditional_t<std::numeric_limits<U>::is_signed, __int128, unsigned __int128>;
        if constexpr (requires (T t) { static_cast<wide_t>(t); })
        {
            ++cases;
            if (from_builtin(static_cast<wide_t>(objs[i])) != in[i]) { ++failures; std::printf("VIOLATION: %s to __int128 of %s\n", name, in[i].str().c_str()); }
        }
        for (std::size_t j {}; j < in.size(); ++j)
        {
            ++cases;
            const T x {objs[i]}, y {objs[j]};
            const auto c {x <=> y};
            const bool ok {(c < 0) == (in[i] < in[j]) && (c > 0) == (in[i] > in[j]) && (c == 0) == (in[i] == in[j]) &&
                           (x == y) == (in[i] == in[j]) && (x != y) == (in[i] != in[j]) && (x < y) == (in[i] < in[j]) &&
                           (x <= y) == (in[i] <= in[j]) && (x > y) == (in[i] > in[j]) && (x >= y) == (in[i] >= in[j])};
            if (!ok) { ++failures; if (failures < 20) { std::printf("VIOLATION: %s compare %s with %s\n", name, in[i].str().c_str(), in[j].str().c_str()); } }
        }
    }
    // sorting with the library's ordering gives the numeric order
    std::vector<std::size_t> idx(in.size());
    for (std::size_t i {}; i < idx.size(); ++i) { idx[i] = i; }
    std::sort(idx.begin(), idx.end(), [&](const std::size_t a, const std::size_t b) { return objs[a] < objs[b]; });
    for (std::size_t i {1}; i < idx.size(); ++i)
    {
        if (in[idx[i - 1]] > in[idx[i]]) { ++failures; std::printf("VIOLATION: %s sort order\n", name); break; }
    }
    if (std::min(objs.front(), objs.back()) != (in.front() < in.back() ? objs.front() : objs.back())) { ++failures; std::printf("VIOLATION: %s std::min\n", name); }
}

int main()
{
    const big p64 {big {1} << 64}, p127 {big {1} << 127}, p128 {big {1} << 128};
    sweep<bounded_uint<0U, 255U>>("bu8", 0, 255);
    sweep<bounded_uint<3U, 60000U>>("bu16", 3, 60000);
    sweep<bounded_uint<0U, 4294967295U>>("bu32", 0, 4294967295U);
    sweep<bounded_uint<1ULL, UINT64_MAX>>("bu64", 1, UINT64_MAX);
    sweep<bounded_uint<uint128 {0}, uint128 {UINT64_MAX, UINT64_MAX}>>("bu128", 0, p128 - 1);
    sweep<bounded_uint<uint128 {5}, uint128 {1, 7}>>("bu128 small", 5, p64 + 7);
    sweep<bounded_int<-128, 127>>("bi8", -128, 127);
    sweep<bounded_int<-30000, 7>>("bi16", -30000, 7);
    sweep<bounded_int<INT32_MIN, INT32_MAX>>("bi32", INT32_MIN, INT32_MAX);
    sweep<bounded_int<INT64_MIN, INT64_MAX>>("bi64", INT64_MIN, INT64_MAX);
    sweep<bounded_int<int128 {INT64_MIN, 0}, int128 {INT64_MAX, UINT64_MAX}>>("bi128", -p127, p127 - 1);
    sweep<bounded_int<int128 {-1, 0}, int128 {1, 7}>>("bi128 small", -p64, p64 + 7);
    std::printf("cases=%ld failures=%ld\n", cases, failures);
    return failures ? 1 : 0;
}
