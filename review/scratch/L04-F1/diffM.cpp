// L04-F1 cmath differential (GCC only: std:: math functions fold in constant evaluation there).
// For each function and input: is the bare std:: call constant, is the wrapper constant, the constant
// value, and the runtime outcome. Reports
//   A  wrapper constant, runtime throws                    (error outcome differs)
//   B  bare std:: call constant, wrapper not constant, runtime returns a value (error outcome differs)
//   C  both return values that differ by more than 8 ulp or in sign or zero-ness (information only)
// Build: -DSN_F=double|float [-DSN_EXTRA='"file.inc"'] (extra inputs, comma separated)

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/cmath.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/opaque.hpp"
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <stdexcept>

namespace bsn = boost::safe_numbers;

using F = SN_F;
using bits_t = std::conditional_t<std::is_same_v<F, float>, std::uint32_t, std::uint64_t>;
using safe_t = std::conditional_t<std::is_same_v<F, float>, bsn::f32, bsn::f64>;

constexpr F fmax_v {std::numeric_limits<F>::max()};
constexpr F fmin_v {std::numeric_limits<F>::min()};
constexpr F fden_v {std::numeric_limits<F>::denorm_min()};
constexpr F finf_v {std::numeric_limits<F>::infinity()};
constexpr F fnan_v {std::numeric_limits<F>::quiet_NaN()};
constexpr F feps_v {std::numeric_limits<F>::epsilon()};

constexpr F inputs[] {
    F(0.0), F(-0.0), fden_v, -fden_v, fmin_v, -fmin_v, feps_v, F(0.25), F(0.5), F(-0.5), F(1.0) - feps_v / 2, F(1.0), F(1.0) + feps_v,
    F(-1.0), F(-1.0) + feps_v / 2, F(-1.0) - feps_v, F(1.5), F(-1.5), F(2.0), F(-2.0), F(2.5), F(-2.5), F(3.0), F(-3.0), F(10.0),
    F(0.1), F(-0.1), F(170.0), F(171.0), F(172.0), F(-170.5), F(34.0), F(35.0), F(36.0), F(88.0), F(89.0), F(127.0), F(128.0),
    F(-149.0), F(-150.0), F(709.0), F(710.0), F(711.0), F(-745.0), F(-746.0), F(1023.0), F(1024.0), F(-1074.0), F(-1075.0),
    F(1e10), F(-1e10), F(4503599627370496.0), F(4503599627370497.0), F(9007199254740992.0), F(8388608.0), F(8388609.0),
    F(1e22), F(1e30), F(-1e30), fmax_v / 2, fmax_v, -fmax_v, finf_v, -finf_v, fnan_v,
#ifdef SN_EXTRA
#  include SN_EXTRA
#endif
};
constexpr std::size_t n_in {std::size(inputs)};

// A smaller grid for the two-argument functions
constexpr F grid[] {F(0.0), F(-0.0), fden_v, fmin_v, F(0.5), F(1.0), F(-1.0), F(2.0), F(-2.0), F(3.0), F(0.1), F(1024.0),
                    F(-1075.0), F(1e30), fmax_v, -fmax_v, finf_v, -finf_v, fnan_v};
constexpr std::size_t n_grid {std::size(grid)};

struct obs
{
    bool bare_const {false};
    bool lib_const {false};
    bits_t bits {0};
};

#define SN_UNARY(fn)                                                                                                   \
    struct u_##fn                                                                                                      \
    {                                                                                                                  \
        static constexpr const char* name {#fn};                                                                       \
        static constexpr F bare(const F x) { return std::fn(x); }                                                      \
        static constexpr safe_t lib(const safe_t x) { return bsn::fn(x); }                                             \
    };

#define SN_BINARY(fn)                                                                                                  \
    struct b_##fn                                                                                                      \
    {                                                                                                                  \
        static constexpr const char* name {#fn};                                                                       \
        static constexpr F bare(const F x, const F y) { return std::fn(x, y); }                                        \
        static constexpr safe_t lib(const safe_t x, const safe_t y) { return bsn::fn(x, y); }                          \
    };

template <class C, std::size_t I>
constexpr obs probe1()
{
    obs o {};
    o.bare_const = sn::constant_evaluable<[] { return C::bare(inputs[I]); }>;
    if constexpr (sn::constant_evaluable<[] { return C::lib(safe_t {inputs[I]}); }>)
    {
        constexpr auto v {C::lib(safe_t {inputs[I]})};
        o.lib_const = true;
        o.bits = std::bit_cast<bits_t>(static_cast<F>(v));
    }
    return o;
}

template <class C, std::size_t I, std::size_t J>
constexpr obs probe2()
{
    obs o {};
    o.bare_const = sn::constant_evaluable<[] { return C::bare(grid[I], grid[J]); }>;
    if constexpr (sn::constant_evaluable<[] { return C::lib(safe_t {grid[I]}, safe_t {grid[J]}); }>)
    {
        constexpr auto v {C::lib(safe_t {grid[I]}, safe_t {grid[J]})};
        o.lib_const = true;
        o.bits = std::bit_cast<bits_t>(static_cast<F>(v));
    }
    return o;
}

static long g_a {0};
static long g_b {0};
static long g_c {0};
static long g_cases {0};

static long ulp_distance(const bits_t x, const bits_t y)
{
    // Distance in representable values for same-sign finite inputs; large otherwise
    constexpr bits_t sign {bits_t {1} << (sizeof(bits_t) * 8 - 1)};
    if ((x & sign) != (y & sign))
    {
        return ((x & ~sign) == 0 && (y & ~sign) == 0) ? 1000000 : 2000000;
    }
    const bits_t d {x > y ? static_cast<bits_t>(x - y) : static_cast<bits_t>(y - x)};
    return d > 1000000 ? 1000000 : static_cast<long>(d);
}

static void judge(const char* name, const double x, const double y, const bool two, const obs& o, const bool rt_threw,
                  const bits_t rt_bits, const char* rt_what)
{
    ++g_cases;
    char args[96];
    if (two)
    {
        std::snprintf(args, sizeof(args), "(%a, %a)", x, y);
    }
    else
    {
        std::snprintf(args, sizeof(args), "(%a)", x);
    }
    if (o.lib_const && rt_threw)
    {
        ++g_a;
        std::printf("A %s%s: constant value 0x%llx, runtime throws %s\n", name, args, static_cast<unsigned long long>(o.bits), rt_what);
    }
    else if (o.bare_const && !o.lib_const && !rt_threw)
    {
        ++g_b;
        std::printf("B %s%s: std:: call is constant, wrapper is not; runtime value 0x%llx\n", name, args,
                    static_cast<unsigned long long>(rt_bits));
    }
    else if (o.lib_const && !rt_threw && ulp_distance(o.bits, rt_bits) > 8)
    {
        ++g_c;
        std::printf("C %s%s: constant 0x%llx, runtime 0x%llx\n", name, args, static_cast<unsigned long long>(o.bits),
                    static_cast<unsigned long long>(rt_bits));
    }
}

template <class C, std::size_t... I>
void run1(std::index_sequence<I...>)
{
    static constexpr std::array<obs, sizeof...(I)> ct {probe1<C, I>()...};
    for (std::size_t i {0}; i < sizeof...(I); ++i)
    {
        bool threw {false};
        bits_t bits {0};
        const char* what {""};
        try
        {
            bits = std::bit_cast<bits_t>(static_cast<F>(C::lib(safe_t {sn::opaque(inputs[i])})));
        }
        catch (const std::overflow_error&)
        {
            threw = true;
            what = "overflow_error";
        }
        catch (const std::underflow_error&)
        {
            threw = true;
            what = "underflow_error";
        }
        catch (const std::domain_error&)
        {
            threw = true;
            what = "domain_error";
        }
        judge(C::name, static_cast<double>(inputs[i]), 0.0, false, ct[i], threw, bits, what);
    }
}

template <class C, std::size_t... K>
void run2(std::index_sequence<K...>)
{
    static constexpr std::array<obs, sizeof...(K)> ct {probe2<C, K / n_grid, K % n_grid>()...};
    for (std::size_t k {0}; k < sizeof...(K); ++k)
    {
        const F x {grid[k / n_grid]};
        const F y {grid[k % n_grid]};
        bool threw {false};
        bits_t bits {0};
        const char* what {""};
        try
        {
            bits = std::bit_cast<bits_t>(static_cast<F>(C::lib(safe_t {sn::opaque(x)}, safe_t {sn::opaque(y)})));
        }
        catch (const std::overflow_error&)
        {
            threw = true;
            what = "overflow_error";
        }
        catch (const std::underflow_error&)
        {
            threw = true;
            what = "underflow_error";
        }
        catch (const std::domain_error&)
        {
            threw = true;
            what = "domain_error";
        }
        judge(C::name, static_cast<double>(x), static_cast<double>(y), true, ct[k], threw, bits, what);
    }
}

#define SN_U(fn) SN_UNARY(fn)
#define SN_B(fn) SN_BINARY(fn)
SN_U(sin) SN_U(cos) SN_U(tan) SN_U(asin) SN_U(acos) SN_U(atan) SN_U(sinh) SN_U(cosh) SN_U(tanh) SN_U(asinh) SN_U(acosh)
SN_U(atanh) SN_U(exp) SN_U(exp2) SN_U(expm1) SN_U(log) SN_U(log2) SN_U(log10) SN_U(log1p) SN_U(logb) SN_U(sqrt) SN_U(cbrt)
SN_U(erf) SN_U(erfc) SN_U(tgamma) SN_U(lgamma) SN_U(floor) SN_U(ceil) SN_U(trunc) SN_U(round) SN_U(nearbyint) SN_U(rint)
SN_U(abs) SN_U(fabs)
SN_B(atan2) SN_B(pow) SN_B(hypot) SN_B(fmod) SN_B(remainder) SN_B(fdim) SN_B(fmin) SN_B(fmax) SN_B(copysign) SN_B(nextafter)

// Two-argument functions restricted to a line, so the threshold inputs reach them
#define SN_UNARY_X(NAME, BARE, LIB)                                                                                    \
    struct u_##NAME                                                                                                    \
    {                                                                                                                  \
        static constexpr const char* name {#NAME};                                                                     \
        static constexpr F bare(const F x) { return BARE; }                                                            \
        static constexpr safe_t lib(const safe_t x) { return LIB; }                                                    \
    };
SN_UNARY_X(hypot_xx, std::hypot(x, x), bsn::hypot(x, x))
SN_UNARY_X(pow_x_2, std::pow(x, F(2)), bsn::pow(x, safe_t {F(2)}))
SN_UNARY_X(pow_x_3, std::pow(x, F(3)), bsn::pow(x, safe_t {F(3)}))
SN_UNARY_X(pow_x_1_5, std::pow(x, F(1.5)), bsn::pow(x, safe_t {F(1.5)}))
SN_UNARY_X(pow_10_x, std::pow(F(10), x), bsn::pow(safe_t {F(10)}, x))
SN_UNARY_X(pow_3_x, std::pow(F(3), x), bsn::pow(safe_t {F(3)}, x))
SN_UNARY_X(fma_xx_x, std::fma(x, x, x), bsn::fma(x, x, x))

#define R1(fn) run1<u_##fn>(std::make_index_sequence<n_in> {});
#define R2(fn) run2<b_##fn>(std::make_index_sequence<n_grid * n_grid> {});

int main()
{
    R1(sin) R1(cos) R1(tan) R1(asin) R1(acos) R1(atan) R1(sinh) R1(cosh) R1(tanh) R1(asinh) R1(acosh)
    R1(atanh) R1(exp) R1(exp2) R1(expm1) R1(log) R1(log2) R1(log10) R1(log1p) R1(logb) R1(sqrt) R1(cbrt)
    R1(erf) R1(erfc) R1(tgamma) R1(lgamma) R1(floor) R1(ceil) R1(trunc) R1(round) R1(nearbyint) R1(rint)
    R1(abs) R1(fabs)
    R1(hypot_xx) R1(pow_x_2) R1(pow_x_3) R1(pow_x_1_5) R1(pow_10_x) R1(pow_3_x) R1(fma_xx_x)
    R2(atan2) R2(pow) R2(hypot) R2(fmod) R2(remainder) R2(fdim) R2(fmin) R2(fmax) R2(copysign) R2(nextafter)
    std::printf("TOTAL cases=%ld A=%ld B=%ld C=%ld\n", g_cases, g_a, g_b, g_c);
    return (g_a == 0 && g_b == 0) ? 0 : 1;
}
