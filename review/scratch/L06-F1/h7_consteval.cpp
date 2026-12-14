// H7: bounded arithmetic and conversions in constant evaluation: values against exact arithmetic for every
// in-domain pair of a window, and "error is not a constant expression" at each kind of frontier.
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/bounded_floats.hpp>
#include <boost/safe_numbers/limits.hpp>
#include "oracle/constexpr_probe.hpp"
#include <cstdio>
#include <cstdint>

using namespace boost::safe_numbers;
using wide = __int128;

// Sum of every result the exact arithmetic places in the domain, computed by the library in constant evaluation.
// Returns -1 on the first disagreement in value.
template <class T, wide Lo, wide Hi, wide WLo, wide WHi>
consteval wide lib_sum()
{
    using U = typename T::basis_type::basis_type;
    constexpr bool sgn {std::numeric_limits<U>::is_signed};
    wide count {};
    for (wide a {WLo}; a <= WHi; ++a)
    {
        const T x {static_cast<U>(a)};
        if (static_cast<wide>(static_cast<U>(x)) != a) { return -1; }
        for (wide b {WLo}; b <= WHi; ++b)
        {
            const T y {static_cast<U>(b)};
            if (a + b >= Lo && a + b <= Hi) { if (static_cast<wide>(static_cast<U>(x + y)) != a + b) { return -1; } ++count; }
            if (a - b >= Lo && a - b <= Hi) { if (static_cast<wide>(static_cast<U>(x - y)) != a - b) { return -1; } ++count; }
            wide p {};
            if (!__builtin_mul_overflow(a, b, &p) && p >= Lo && p <= Hi) { if (static_cast<wide>(static_cast<U>(x * y)) != p) { return -1; } ++count; }
            if (b != 0 && a / b >= Lo && a / b <= Hi) { if (static_cast<wide>(static_cast<U>(x / y)) != a / b) { return -1; } ++count; }
            if (b != 0 && a % b >= Lo && a % b <= Hi) { if (static_cast<wide>(static_cast<U>(x % y)) != a % b) { return -1; } ++count; }
            if ((x <=> y) != (a <=> b)) { return -1; }
            if ((x == y) != (a == b)) { return -1; }
        }
        if (a + 1 <= Hi) { T z {x}; ++z; if (static_cast<wide>(static_cast<U>(z)) != a + 1) { return -1; } ++count; }
        if (a - 1 >= Lo) { T z {x}; --z; if (static_cast<wide>(static_cast<U>(z)) != a - 1) { return -1; } ++count; }
        if constexpr (sgn)
        {
            if (-a >= Lo && -a <= Hi) { if (static_cast<wide>(static_cast<U>(-x)) != -a) { return -1; } ++count; }
        }
    }
    return count;
}

#define CE(T, lo, hi, wlo, whi) static_assert(lib_sum<T, lo, hi, wlo, whi>() > 0)

using B1 = bounded_uint<10U, 50U>;
CE(B1, 10, 50, 10, 50);
using B2 = bounded_uint<0U, 255U>;
CE(B2, 0, 255, 0, 40);
CE(B2, 0, 255, 215, 255);
using B3 = bounded_uint<250U, 290U>;
CE(B3, 250, 290, 250, 290);
using B4 = bounded_uint<0U, 4294967295U>;
CE(B4, 0, 4294967295LL, 4294967295LL - 30, 4294967295LL);
CE(B4, 0, 4294967295LL, 65520, 65550);
using B5 = bounded_uint<5ULL, UINT64_MAX>;
CE(B5, 5, static_cast<wide>(UINT64_MAX), static_cast<wide>(UINT64_MAX) - 30, static_cast<wide>(UINT64_MAX));
CE(B5, 5, static_cast<wide>(UINT64_MAX), 4294967280LL, 4294967310LL);
using S1 = bounded_int<-20, 20>;
CE(S1, -20, 20, -20, 20);
using S2 = bounded_int<-128, 127>;
CE(S2, -128, 127, -128, -98);
CE(S2, -128, 127, 97, 127);
CE(S2, -128, 127, -15, 15);
using S3 = bounded_int<-129, -100>;
CE(S3, -129, -100, -129, -100);
using S4 = bounded_int<INT32_MIN, INT32_MAX>;
CE(S4, INT32_MIN, INT32_MAX, static_cast<wide>(INT32_MIN), static_cast<wide>(INT32_MIN) + 30);
CE(S4, INT32_MIN, INT32_MAX, 46330, 46350);
using S5 = bounded_int<INT64_MIN, INT64_MAX - 1>;
CE(S5, INT64_MIN, INT64_MAX - 1, static_cast<wide>(INT64_MIN), static_cast<wide>(INT64_MIN) + 30);
CE(S5, INT64_MIN, INT64_MAX - 1, static_cast<wide>(INT64_MAX) - 31, static_cast<wide>(INT64_MAX) - 1);
CE(S5, INT64_MIN, INT64_MAX - 1, 3037000490LL, 3037000510LL);

// 128-bit bases: a few exact values
using boost::int128::uint128;
using boost::int128::int128;
using U128 = bounded_uint<uint128 {0}, uint128 {UINT64_MAX, UINT64_MAX}>;
static_assert(static_cast<uint128>(U128 {uint128 {0, UINT64_MAX}} + U128 {uint128 {1}}) == uint128 {1, 0});
static_assert(static_cast<uint128>(U128 {uint128 {0, UINT64_MAX}} * U128 {uint128 {0, UINT64_MAX}}) == uint128 {UINT64_MAX - 1, 1});
static_assert(static_cast<uint128>(U128 {uint128 {1, 0}} - U128 {uint128 {1}}) == uint128 {0, UINT64_MAX});
static_assert(!SN_IS_CONSTANT(U128 {uint128 {UINT64_MAX, UINT64_MAX}} + U128 {uint128 {1}}));
static_assert(!SN_IS_CONSTANT(U128 {uint128 {1, 0}} * U128 {uint128 {1, 0}}));
using I128 = bounded_int<int128 {INT64_MIN, 0}, int128 {INT64_MAX, UINT64_MAX}>;
static_assert(static_cast<int128>(I128 {int128 {-1}} * I128 {int128 {INT64_MAX, UINT64_MAX}}) == int128 {INT64_MIN, 1});
static_assert(!SN_IS_CONSTANT(I128 {int128 {INT64_MIN, 0}} * I128 {int128 {-1}}));
static_assert(!SN_IS_CONSTANT(-I128 {int128 {INT64_MIN, 0}}));
static_assert(!SN_IS_CONSTANT(I128 {int128 {INT64_MIN, 0}} / I128 {int128 {-1}}));
static_assert(!SN_IS_CONSTANT(I128 {int128 {INT64_MIN, 0}} - I128 {int128 {1}}));

// errors are not constant expressions (controls first)
static_assert(SN_IS_CONSTANT(B1 {std::uint8_t {20}} + B1 {std::uint8_t {30}}));
static_assert(!SN_IS_CONSTANT(B1 {std::uint8_t {20}} + B1 {std::uint8_t {31}}));    // above Max, fits u8
static_assert(!SN_IS_CONSTANT(B1 {std::uint8_t {20}} - B1 {std::uint8_t {11}}));    // below Min
static_assert(!SN_IS_CONSTANT(B1 {std::uint8_t {10}} - B1 {std::uint8_t {11}}));    // below 0
static_assert(!SN_IS_CONSTANT(B1 {std::uint8_t {50}} * B1 {std::uint8_t {50}}));    // above 255
static_assert(!SN_IS_CONSTANT(B1 {std::uint8_t {10}} / B1 {std::uint8_t {10}}));    // 1 < Min
static_assert(!SN_IS_CONSTANT(B1 {std::uint8_t {10}} % B1 {std::uint8_t {10}}));    // 0 < Min
static_assert(!SN_IS_CONSTANT(B1 {std::uint8_t {9}}));
static_assert(!SN_IS_CONSTANT(B1 {std::uint8_t {51}}));
static_assert(!SN_IS_CONSTANT(B2 {std::uint8_t {5}} / B2 {std::uint8_t {0}}));
static_assert(!SN_IS_CONSTANT(B2 {std::uint8_t {5}} % B2 {std::uint8_t {0}}));
static_assert(!SN_IS_CONSTANT([] { B1 z {std::uint8_t {50}}; ++z; return z; }()));
static_assert(!SN_IS_CONSTANT([] { B1 z {std::uint8_t {10}}; --z; return z; }()));
static_assert(!SN_IS_CONSTANT([] { B2 z {std::uint8_t {255}}; z++; return z; }()));
static_assert(!SN_IS_CONSTANT([] { B2 z {std::uint8_t {0}}; z--; return z; }()));
static_assert(!SN_IS_CONSTANT([] { B1 z {std::uint8_t {30}}; z += z; return z; }()));
static_assert(!SN_IS_CONSTANT(-S2 {std::int8_t {-128}}));
static_assert(!SN_IS_CONSTANT(S2 {std::int8_t {-128}} / S2 {std::int8_t {-1}}));
static_assert(!SN_IS_CONSTANT(S2 {std::int8_t {-128}} % S2 {std::int8_t {-1}}));
static_assert(!SN_IS_CONSTANT(-S3 {std::int16_t {-100}}));
static_assert(!SN_IS_CONSTANT(S1 {std::int8_t {21}}));
static_assert(!SN_IS_CONSTANT(S1 {std::int8_t {-21}}));
// conversions
static_assert(SN_IS_CONSTANT(static_cast<std::uint8_t>(B3 {std::uint16_t {255}})));
static_assert(!SN_IS_CONSTANT(static_cast<std::uint8_t>(B3 {std::uint16_t {256}})));
static_assert(!SN_IS_CONSTANT(static_cast<u8>(B3 {std::uint16_t {256}})));
static_assert(static_cast<std::uint8_t>(B3 {std::uint16_t {255}}) == 255);
static_assert(SN_IS_CONSTANT(static_cast<B1>(B3 {std::uint16_t {250}}) == B1 {std::uint8_t {10}}) == false);  // 250 is outside [10, 50]
static_assert(!SN_IS_CONSTANT(static_cast<std::int8_t>(S4 {128})));
static_assert(!SN_IS_CONSTANT(static_cast<std::int8_t>(S4 {-129})));
static_assert(static_cast<std::int8_t>(S4 {-128}) == -128);
static_assert(static_cast<std::int64_t>(S2 {std::int8_t {-128}}) == -128);
static_assert(static_cast<int128>(S2 {std::int8_t {-128}}) == int128 {-128});
static_assert(static_cast<I128>(S2 {std::int8_t {-128}}) == I128 {int128 {-128}});
// bounded_float
using F1 = bounded_float<0.0, 1.0>;
static_assert(static_cast<double>(F1 {0.25} + F1 {0.5}) == 0.75);
static_assert(!SN_IS_CONSTANT(F1 {0.75} + F1 {0.5}));
static_assert(!SN_IS_CONSTANT(F1 {0.25} - F1 {0.5}));
static_assert(!SN_IS_CONSTANT(F1 {0.5} / F1 {0.0}));
static_assert(!SN_IS_CONSTANT(F1 {0.0} / F1 {0.0}));
static_assert(!SN_IS_CONSTANT(F1 {1.5}));
static_assert(!SN_IS_CONSTANT(F1 {std::numeric_limits<double>::quiet_NaN()}));
static_assert(SN_IS_CONSTANT(static_cast<float>(F1 {0.5})));

int main()
{
    std::printf("constant evaluation agrees\n");
    return 0;
}
