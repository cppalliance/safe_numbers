// L04-F3 H5: ldexp / scalbn / scalbln / fma in constant evaluation (GCC folds them) against the
// runtime call: a different error outcome is a finding (C.CMATH.VALUE.2, C.CMATH.CONSTEXPR.1).
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include "oracle/constexpr_probe.hpp"
#include <bit>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <limits>

using namespace boost::safe_numbers;

static int g_cases {0};
static int g_const {0};
static int g_bad {0};

template <class T>
constexpr auto to_d(const T v) -> double
{
    return static_cast<double>(static_cast<typename T::basis_type>(v));
}

template <auto F>
constexpr auto ce_bits() -> std::uint64_t
{
    if constexpr (sn::constant_evaluable<F>)
    {
        constexpr auto v {F()};
        return std::bit_cast<std::uint64_t>(to_d(v));
    }
    else
    {
        return 0U;
    }
}

template <class G>
void row(const char* name, const bool is_const, const std::uint64_t cbits, G rt)
{
    ++g_cases;
    bool threw {false};
    std::uint64_t rbits {0};
    try
    {
        rbits = std::bit_cast<std::uint64_t>(to_d(rt()));
    }
    catch (const std::exception&)
    {
        threw = true;
    }
    if (is_const)
    {
        ++g_const;
        if (threw)
        {
            ++g_bad;
            std::printf("VIOLATION: %s is a constant expression but throws at runtime\n", name);
        }
        else if (cbits != rbits)
        {
            ++g_bad;
            std::printf("VIOLATION: %s constant bits %016llx runtime bits %016llx\n", name,
                        static_cast<unsigned long long>(cbits), static_cast<unsigned long long>(rbits));
        }
    }
}

#define ROW3(fn, X, E)                                                                                           \
    row(#fn "(f64{" #X "}, " #E ")", SN_IS_CONSTANT(fn(f64 {X}, E)), ce_bits<[] { return fn(f64 {X}, E); }>(),    \
        [] { return fn(f64 {sn::opaque(static_cast<double>(X))}, sn::opaque(E)); });                             \
    row(#fn "(f32{" #X "f}, " #E ")", SN_IS_CONSTANT(fn(f32 {X##f}, E)), ce_bits<[] { return fn(f32 {X##f}, E); }>(), \
        [] { return fn(f32 {sn::opaque(X##f)}, sn::opaque(E)); });

#define ROWS(X)                                                                           \
    ROW3(ldexp, X, 0) ROW3(ldexp, X, 1) ROW3(ldexp, X, -1) ROW3(ldexp, X, 127) ROW3(ldexp, X, 128)         \
    ROW3(ldexp, X, 1023) ROW3(ldexp, X, 1024) ROW3(ldexp, X, -149) ROW3(ldexp, X, -150) ROW3(ldexp, X, -1074) \
    ROW3(ldexp, X, -1075) ROW3(ldexp, X, 2200) ROW3(ldexp, X, -2200) ROW3(ldexp, X, INT_MAX) ROW3(ldexp, X, INT_MIN) \
    ROW3(scalbn, X, 1) ROW3(scalbn, X, 128) ROW3(scalbn, X, 1024) ROW3(scalbn, X, -1075) ROW3(scalbn, X, INT_MAX) ROW3(scalbn, X, INT_MIN) \
    ROW3(scalbln, X, 1L) ROW3(scalbln, X, 128L) ROW3(scalbln, X, 1024L) ROW3(scalbln, X, -1075L) ROW3(scalbln, X, LONG_MAX) ROW3(scalbln, X, LONG_MIN)

#define FMA(X, Y, Z)                                                                                              \
    row("fma(f64 " #X ", " #Y ", " #Z ")", SN_IS_CONSTANT(fma(f64 {X}, f64 {Y}, f64 {Z})),                        \
        ce_bits<[] { return fma(f64 {X}, f64 {Y}, f64 {Z}); }>(),                                                 \
        [] { return fma(f64 {sn::opaque(static_cast<double>(X))}, f64 {sn::opaque(static_cast<double>(Y))}, f64 {sn::opaque(static_cast<double>(Z))}); });

int main()
{
    ROWS(1.0) ROWS(-1.5) ROWS(0.0) ROWS(3.0e38) ROWS(1.0e-38) ROWS(0.75)
    FMA(1.0, 2.0, 3.0) FMA(1.0e308, 10.0, -1.0e308) FMA(1.0e308, 10.0, 0.0) FMA(1.0e200, 1.0e200, -1.0e308)
    FMA(0.1, 10.0, -1.0) FMA(1.7976931348623157e308, 1.0000000000000002, -1.7976931348623157e308)
    FMA(-1.0e308, 10.0, 1.0e308) FMA(0.0, 1.0e308, 5.0) FMA(4.9e-324, 0.5, 0.0) FMA(1.0, 1.0, -1.0)
    std::printf("cases %d constant %d bad %d\n", g_cases, g_const, g_bad);
    std::printf("%s\n", g_bad == 0 ? "RESULT: clean" : "RESULT: PROBLEMS");
    return g_bad == 0 ? 0 : 1;
}
