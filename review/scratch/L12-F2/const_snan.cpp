// Probe: signaling NaN operands that the optimizer can see as constants (no opaque()).
// Every case must report invalid_operation at every optimization level.
#include <boost/safe_numbers/floats.hpp>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

static int g_calls {};
static error_kind g_kind {};

struct handler
{
    template <typename B>
    constexpr auto on_error(const error_kind k, const B fallback, const char*) const noexcept -> B
    {
        if (!std::is_constant_evaluated())
        {
            ++g_calls;
            g_kind = k;
        }
        return fallback;
    }
};

using h32 = basic_f32<handler>;
using h64 = basic_f64<handler>;

constexpr h32 k_snan32 {std::numeric_limits<float>::signaling_NaN()};
constexpr h64 k_snan64 {std::numeric_limits<double>::signaling_NaN()};
static const h32 s_snan32 {std::bit_cast<float>(std::uint32_t {0xffbfffffU})};
static const h64 s_snan64 {std::bit_cast<double>(std::uint64_t {0x7ff0000000000001ULL})};
constexpr f32 t_snan32 {std::numeric_limits<float>::signaling_NaN()};
constexpr f64 t_snan64 {std::numeric_limits<double>::signaling_NaN()};

static int g_bad {};

template <typename F>
static void expect_invalid(const char* what, F&& f)
{
    g_calls = 0;
    static_cast<void>(f());
    if (g_calls != 1 || g_kind != error_kind::invalid_operation)
    {
        ++g_bad;
        std::printf("MISMATCH: %s: handler calls=%d kind=%d\n", what, g_calls, static_cast<int>(g_kind));
    }
}

template <typename F>
static void expect_invalid_throw(const char* what, F&& f)
{
    std::string msg {"none"};
    try
    {
        static_cast<void>(f());
    }
    catch (const std::domain_error& e)
    {
        msg = e.what();
    }
    if (msg.rfind("Invalid operation", 0) != 0)
    {
        ++g_bad;
        std::printf("MISMATCH: %s: what() = \"%s\"\n", what, msg.c_str());
    }
}

template <typename T>
static constexpr T through(const T v)
{
    return v;
}

struct holder
{
    h32 a;
    h64 b;
};

int main()
{
    expect_invalid("constexpr global + 1", [] { return k_snan32 + h32 {1.0f}; });
    expect_invalid("1 - constexpr global", [] { return h32 {1.0f} - k_snan32; });
    expect_invalid("constexpr global * 1", [] { return k_snan32 * h32 {1.0f}; });
    expect_invalid("constexpr global / 1", [] { return k_snan32 / h32 {1.0f}; });
    expect_invalid("1 / constexpr global", [] { return h32 {1.0f} / k_snan32; });
    expect_invalid("global * 0", [] { return k_snan32 * h32 {0.0f}; });
    expect_invalid("global - global", [] { return k_snan32 - k_snan32; });
    expect_invalid("global + inf", [] { return k_snan32 + h32 {std::numeric_limits<float>::infinity()}; });
    expect_invalid("global + qnan", [] { return k_snan32 + h32 {std::numeric_limits<float>::quiet_NaN()}; });
    expect_invalid("qnan / global", [] { return h32 {std::numeric_limits<float>::quiet_NaN()} / k_snan32; });
    expect_invalid("f64 constexpr global + 1", [] { return k_snan64 + h64 {1.0}; });
    expect_invalid("f64 1 - constexpr global", [] { return h64 {1.0} - k_snan64; });
    expect_invalid("f64 constexpr global * 1", [] { return k_snan64 * h64 {1.0}; });
    expect_invalid("f64 constexpr global / 1", [] { return k_snan64 / h64 {1.0}; });
    expect_invalid("f64 0 / global", [] { return h64 {0.0} / k_snan64; });
    expect_invalid("static const (negative, max payload) + 1", [] { return s_snan32 + h32 {1.0f}; });
    expect_invalid("static const f64 * 2", [] { return s_snan64 * h64 {2.0}; });
    expect_invalid("local numeric_limits", [] { const h32 x {std::numeric_limits<float>::signaling_NaN()}; return x + h32 {1.0f}; });
    expect_invalid("local builtin_nansf", [] { const h32 x {__builtin_nansf("")}; return x * h32 {1.0f}; });
    expect_invalid("local builtin_nans payload", [] { const h64 x {__builtin_nans("0x123")}; return h64 {3.0} - x; });
    expect_invalid("bit_cast local", [] { const h32 x {std::bit_cast<float>(std::uint32_t {0x7f800001U})}; return x / h32 {3.0f}; });
    expect_invalid("through function", [] { return through(k_snan32) + through(h32 {1.0f}); });
    expect_invalid("through raw float function", [] { const h32 x {through(std::numeric_limits<float>::signaling_NaN())}; return x + h32 {1.0f}; });
    expect_invalid("round trip static_cast", [] { const h32 x {static_cast<float>(k_snan32)}; return x + h32 {1.0f}; });
    expect_invalid("struct member", [] { const holder h {k_snan32, k_snan64}; return h.a + h32 {1.0f}; });
    expect_invalid("struct member f64", [] { const holder h {k_snan32, k_snan64}; return h.b * h64 {1.0}; });
    expect_invalid("ternary", [] { const h32 x {k_snan32 == k_snan32 ? h32 {1.0f} : k_snan32}; return x - h32 {1.0f}; });
    expect_invalid("array element", [] { const h32 arr[3] {h32 {1.0f}, k_snan32, h32 {2.0f}}; return arr[1] + arr[2]; });
    expect_invalid_throw("throwing constexpr global + 1", [] { return t_snan32 + f32 {1.0f}; });
    expect_invalid_throw("throwing 1 / constexpr global", [] { return f32 {1.0f} / t_snan32; });
    expect_invalid_throw("throwing f64 global * 1", [] { return t_snan64 * f64 {1.0}; });
    expect_invalid_throw("throwing f64 global - global", [] { return t_snan64 - t_snan64; });
    expect_invalid_throw("throwing local", [] { const f64 x {std::numeric_limits<double>::signaling_NaN()}; return x + f64 {1.0}; });
    std::printf("%s (%d)\n", g_bad == 0 ? "ok" : "bad", g_bad);
    return g_bad == 0 ? 0 : 1;
}
