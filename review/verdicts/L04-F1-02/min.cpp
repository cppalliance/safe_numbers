// L04-F1-02 minimized. No harness headers.
// CASE unset: runtime half only; returns 0 when every runtime result is the IEEE value, else 1.
// CASE=n: one constant-evaluated operation; the build fails when it is not a constant expression.
// CASE=n with BARE: the same operation on the raw float or double, as a control.

#include <boost/safe_numbers.hpp>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <utility>

using namespace boost::safe_numbers;

// The wrapping handler shown in policies.adoc: returns the fallback, never throws
struct wrapping_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

using wrap_f64 = basic_f64<wrapping_handler>;

constexpr double dmax {std::numeric_limits<double>::max()};
constexpr double dinf {std::numeric_limits<double>::infinity()};
constexpr double dnan {std::numeric_limits<double>::quiet_NaN()};
constexpr float fmax_f {std::numeric_limits<float>::max()};
constexpr float finf {std::numeric_limits<float>::infinity()};

// Raw operations on function parameters, the same shape as the library code
template <typename T>
constexpr auto bare_add(const T a, const T b) -> T
{
    return a + b;
}

template <typename T>
constexpr auto bare_sub(const T a, const T b) -> T
{
    return a - b;
}

template <typename T>
constexpr auto bare_mul(const T a, const T b) -> T
{
    return a * b;
}

template <typename T>
constexpr auto bare_div(const T a, const T b) -> T
{
    return a / b;
}

// Value of an overflowing_* result; 0.0 when the flag is not set, which no expectation below accepts
constexpr auto flagged(const std::pair<f64, bool> p) -> double
{
    return p.second ? static_cast<double>(p.first) : 0.0;
}

#ifdef CASE

#if CASE == 1
#  define LIB_EXPR static_cast<double>(wrap_f64 {dmax} + wrap_f64 {dmax})
#  define BARE_EXPR bare_add(dmax, dmax)
#  define IS_EXPECTED(v) ((v) == dinf)
#elif CASE == 2
#  define LIB_EXPR flagged(overflowing_add(f64 {dmax}, f64 {dmax}))
#  define BARE_EXPR bare_add(dmax, dmax)
#  define IS_EXPECTED(v) ((v) == dinf)
#elif CASE == 3
#  define LIB_EXPR static_cast<double>(sat_f64 {dmax} + sat_f64 {dmax})
#  define BARE_EXPR bare_add(dmax, dmax)
#  define IS_EXPECTED(v) ((v) == dinf)
#elif CASE == 4
#  define LIB_EXPR static_cast<float>(sat_f32 {fmax_f} * sat_f32 {2.0F})
#  define BARE_EXPR bare_mul(fmax_f, 2.0F)
#  define IS_EXPECTED(v) ((v) == finf)
#elif CASE == 5
#  define LIB_EXPR static_cast<double>(wrap_f64 {1.0} / wrap_f64 {0.0})
#  define BARE_EXPR bare_div(1.0, 0.0)
#  define IS_EXPECTED(v) ((v) == dinf)
#elif CASE == 6
#  define LIB_EXPR flagged(overflowing_div(f64 {1.0}, f64 {0.0}))
#  define BARE_EXPR bare_div(1.0, 0.0)
#  define IS_EXPECTED(v) ((v) == dinf)
#elif CASE == 7
#  define LIB_EXPR static_cast<double>(sat_f64 {1.0} / sat_f64 {0.0})
#  define BARE_EXPR bare_div(1.0, 0.0)
#  define IS_EXPECTED(v) ((v) == dinf)
#elif CASE == 8
#  define LIB_EXPR static_cast<double>(wrap_f64 {dnan} + wrap_f64 {1.0})
#  define BARE_EXPR bare_add(dnan, 1.0)
#  define IS_EXPECTED(v) ((v) != (v))
#elif CASE == 9
#  define LIB_EXPR flagged(overflowing_add(f64 {dnan}, f64 {1.0}))
#  define BARE_EXPR bare_add(dnan, 1.0)
#  define IS_EXPECTED(v) ((v) != (v))
#elif CASE == 10
#  define LIB_EXPR static_cast<double>(sat_f64 {dnan} + sat_f64 {1.0})
#  define BARE_EXPR bare_add(dnan, 1.0)
#  define IS_EXPECTED(v) ((v) != (v))
#elif CASE == 11
#  define LIB_EXPR flagged(overflowing_sub(f64 {dinf}, f64 {dinf}))
#  define BARE_EXPR bare_sub(dinf, dinf)
#  define IS_EXPECTED(v) ((v) != (v))
#elif CASE == 12
// Control: a finite result
#  define LIB_EXPR static_cast<double>(wrap_f64 {1.0} / wrap_f64 {2.0})
#  define BARE_EXPR bare_div(1.0, 2.0)
#  define IS_EXPECTED(v) ((v) == 0.5)
#elif CASE == 13
// Control: an infinite operand and an infinite result
#  define LIB_EXPR flagged(overflowing_mul(f64 {dinf}, f64 {2.0}))
#  define BARE_EXPR bare_mul(dinf, 2.0)
#  define IS_EXPECTED(v) ((v) == dinf)
#else
#  error "unknown CASE"
#endif

#ifdef BARE
constexpr auto cv {BARE_EXPR};
#else
constexpr auto cv {LIB_EXPR};
#endif

// Where the expression is accepted, its value must be the IEEE value
static_assert(IS_EXPECTED(cv));

#endif // CASE

constexpr std::uint64_t inf_bits {0x7ff0000000000000ULL};
constexpr std::uint32_t inf_bits_f {0x7f800000U};

auto is_inf(const double v) -> bool
{
    return std::bit_cast<std::uint64_t>(v) == inf_bits;
}

auto is_nan(const double v) -> bool
{
    return (std::bit_cast<std::uint64_t>(v) & 0x7fffffffffffffffULL) > inf_bits;
}

int main()
{
    volatile double vmax {dmax};
    volatile double vone {1.0};
    volatile double vzero {0.0};
    volatile double vnan {dnan};
    volatile double vinf {dinf};
    volatile float vfmax {fmax_f};
    volatile float vftwo {2.0F};

    const double max {vmax};
    const double one {vone};
    const double zero {vzero};
    const double nan {vnan};
    const double inf {vinf};
    const float fmax {vfmax};
    const float ftwo {vftwo};

    const auto ovf_add {overflowing_add(f64 {max}, f64 {max})};
    const auto ovf_div {overflowing_div(f64 {one}, f64 {zero})};
    const auto ovf_nan {overflowing_add(f64 {nan}, f64 {one})};
    const auto ovf_sub {overflowing_sub(f64 {inf}, f64 {inf})};

    const bool ok[] {
        is_inf(static_cast<double>(wrap_f64 {max} + wrap_f64 {max})),
        is_inf(static_cast<double>(ovf_add.first)) && ovf_add.second,
        is_inf(static_cast<double>(sat_f64 {max} + sat_f64 {max})),
        std::bit_cast<std::uint32_t>(static_cast<float>(sat_f32 {fmax} * sat_f32 {ftwo})) == inf_bits_f,
        is_inf(static_cast<double>(wrap_f64 {one} / wrap_f64 {zero})),
        is_inf(static_cast<double>(ovf_div.first)) && ovf_div.second,
        is_inf(static_cast<double>(sat_f64 {one} / sat_f64 {zero})),
        is_nan(static_cast<double>(wrap_f64 {nan} + wrap_f64 {one})),
        is_nan(static_cast<double>(ovf_nan.first)) && ovf_nan.second,
        is_nan(static_cast<double>(sat_f64 {nan} + sat_f64 {one})),
        is_nan(static_cast<double>(ovf_sub.first)) && ovf_sub.second,
    };

    auto bad {0};
    auto index {1};
    for (const auto good : ok)
    {
        if (!good)
        {
            std::printf("runtime case %d: unexpected result\n", index);
            ++bad;
        }
        ++index;
    }

    if (bad == 0)
    {
        std::printf("runtime: all 11 cases return the IEEE value without error\n");
    }
    return bad == 0 ? 0 : 1;
}
