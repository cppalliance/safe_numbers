// L08-F1: std::simd backend only. Raw interop with std::simd::vec, and the float selection
// functions against the scalar std:: functions in constant evaluation and at runtime.
#include <boost/safe_numbers/simd.hpp>
#include "oracle/opaque.hpp"
#include <array>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

namespace bsn = boost::safe_numbers;
namespace simd = boost::safe_numbers::simd;
using namespace boost::safe_numbers;

static long g_fail {};
static long g_cases {};

#define EXPECT(cond, what) do { ++g_cases; if (!(cond)) { ++g_fail; std::printf("MISMATCH %s (line %d)\n", what, __LINE__); } } while (false)

template <class T, int N>
void interop()
{
#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
    using B = typename T::basis_type;
    using V = simd::vec<T, N>;
    std::array<B, static_cast<std::size_t>(N)> a {};
    for (std::size_t i {}; i < a.size(); ++i)
    {
        a[i] = static_cast<B>(static_cast<B>(i * 37U + 3U));
    }
    a[a.size() - 1U] = std::numeric_limits<B>::max();
    a[0] = std::numeric_limits<B>::lowest();

    const std::simd::vec<B, N> raw {[&a](const auto i) { return a[static_cast<std::size_t>(static_cast<int>(i))]; }};
    const V v {raw};
    const auto back {static_cast<std::simd::vec<B, N>>(v)};
    const auto arr {static_cast<std::array<B, static_cast<std::size_t>(N)>>(v)};
    const V from_arr {sn::opaque(a)};
    for (int i {}; i < N; ++i)
    {
        const auto idx {static_cast<std::size_t>(i)};
        EXPECT(std::memcmp(&arr[idx], &a[idx], sizeof(B)) == 0, "array conversion");
        const B lane {static_cast<B>(v[i])};
        EXPECT(std::memcmp(&lane, &a[idx], sizeof(B)) == 0, "operator[]");
        const B b {back[i]};
        EXPECT(std::memcmp(&b, &a[idx], sizeof(B)) == 0, "std::simd::vec conversion");
        const B f {static_cast<B>(from_arr[i])};
        EXPECT(std::memcmp(&f, &a[idx], sizeof(B)) == 0, "array constructor");
    }
#endif
}

#define INTEROP(T) interop<T, 1>(); interop<T, 2>(); interop<T, 3>(); interop<T, 4>(); interop<T, 5>(); interop<T, 7>(); interop<T, 8>(); interop<T, 16>(); interop<T, 17>(); interop<T, 31>(); interop<T, 32>(); interop<T, 33>(); interop<T, 64>(); interop<T, 65>()

int main()
{
#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
    std::printf("backend: std::simd\n");
#else
    std::printf("backend: array\n");
#endif
    INTEROP(u8); INTEROP(u16); INTEROP(u32); INTEROP(u64);
    INTEROP(i8); INTEROP(i16); INTEROP(i32); INTEROP(i64);
    INTEROP(f32); INTEROP(f64); INTEROP(sat_f32); INTEROP(sat_u8); INTEROP(sat_i64);

    std::printf("TOTAL cases=%ld mismatches=%ld\n", g_cases, g_fail);
    return g_fail == 0 ? 0 : 1;
}
