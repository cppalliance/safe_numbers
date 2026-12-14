// Refinement of x87_band.cpp: the value the handler receives and the value the operation
// delivers are read as stored bytes through a function that is not inlined, and compared with
// the bare operation built with the same flags.
#include <boost/safe_numbers/floats.hpp>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <random>

using namespace boost::safe_numbers;

[[gnu::noinline]] void sn_store_bytes(const void* const from, const std::size_t n, unsigned char* const to)
{
    std::memcpy(to, from, n);
}

static int g_calls {};
static error_kind g_kind {};
static unsigned char g_fallback[8] {};

struct handler
{
    template <typename B>
    constexpr auto on_error(const error_kind k, const B fallback, const char*) const noexcept -> B
    {
        if (!std::is_constant_evaluated())
        {
            ++g_calls;
            g_kind = k;
            sn_store_bytes(&fallback, sizeof(B), g_fallback);
        }
        return fallback;
    }
};

template <typename B>
[[gnu::noinline]] B sn_hide(const B v)
{
    volatile B x {v};
    return x;
}

template <typename B, typename Bits>
static bool finite_bits(const unsigned char* const p)
{
    Bits b {};
    std::memcpy(&b, p, sizeof(b));
    const int exp_bits {static_cast<int>(sizeof(B) * 8 - std::numeric_limits<B>::digits)};
    const Bits exp_mask {static_cast<Bits>(((Bits {1} << exp_bits) - 1U) << (std::numeric_limits<B>::digits - 1))};
    return (b & exp_mask) != exp_mask;
}

template <typename H, typename B, typename Bits>
static void run(const char* name)
{
    std::mt19937_64 gen {1212};
    std::uniform_real_distribution<long double> unit {0.0L, 1.0L};
    const long double max {std::numeric_limits<B>::max()};
    const long double half_ulp {std::ldexp(1.0L, std::numeric_limits<B>::max_exponent - std::numeric_limits<B>::digits - 1)};
    long n_band {};
    long n_plain {};
    long n_err_finite_fallback {};
    long n_err_inf_fallback {};
    long n_result_differs_from_bare {};
    long n_bare_nonfinite {};
    long n_other {};
    for (int i {}; i < 200000; ++i)
    {
        const int op {i % 4};
        B a {};
        B b {};
        const long double t {unit(gen)};
        if (op == 0)
        {
            a = std::numeric_limits<B>::max();
            b = static_cast<B>(t * half_ulp);
        }
        else if (op == 1)
        {
            a = std::numeric_limits<B>::lowest();
            b = static_cast<B>(t * half_ulp);
        }
        else if (op == 2)
        {
            a = static_cast<B>(1.0L + t);
            b = static_cast<B>((max + t * half_ulp * 0.5L) / static_cast<long double>(a));
        }
        else
        {
            b = static_cast<B>(0.5L + t * 0.5L);
            a = static_cast<B>((max + t * half_ulp * 0.5L) * static_cast<long double>(b));
        }
        a = sn_hide(a);
        b = sn_hide(b);
        volatile long double la {a};
        volatile long double lb {b};
        const long double exact {op == 0 ? la + lb : op == 1 ? la - lb : op == 2 ? la * lb : la / lb};
        const long double mag {exact < 0 ? -exact : exact};
        if (!(mag > max && mag < max + half_ulp))
        {
            continue;
        }
        ++n_band;
        const B bare {op == 0 ? a + b : op == 1 ? a - b : op == 2 ? a * b : a / b};
        unsigned char bare_bytes[8] {};
        sn_store_bytes(&bare, sizeof(B), bare_bytes);
        const H x {a};
        const H y {b};
        g_calls = 0;
        const H r {op == 0 ? x + y : op == 1 ? x - y : op == 2 ? x * y : x / y};
        unsigned char result_bytes[8] {};
        sn_store_bytes(&r, sizeof(B), result_bytes);
        const bool bare_finite {finite_bits<B, Bits>(bare_bytes)};
        const bool result_finite {finite_bits<B, Bits>(result_bytes)};
        if (!bare_finite)
        {
            ++n_bare_nonfinite;
        }
        if (std::memcmp(bare_bytes, result_bytes, sizeof(B)) != 0)
        {
            ++n_result_differs_from_bare;
        }
        if (g_calls == 0 && result_finite)
        {
            ++n_plain;
        }
        else if (g_calls == 1 && (g_kind == error_kind::overflow || g_kind == error_kind::underflow))
        {
            if (finite_bits<B, Bits>(g_fallback))
            {
                ++n_err_finite_fallback;
            }
            else
            {
                ++n_err_inf_fallback;
            }
        }
        else
        {
            ++n_other;
        }
    }
    std::printf("%s: band cases %ld; no error, finite result %ld; error with a finite stored fallback %ld; error with a non-finite stored fallback %ld; "
                "other %ld; delivered bytes differ from the bare operation %ld; bare operation not finite %ld\n",
                name, n_band, n_plain, n_err_finite_fallback, n_err_inf_fallback, n_other, n_result_differs_from_bare, n_bare_nonfinite);
}

int main()
{
    std::printf("FLT_EVAL_METHOD=%d\n", static_cast<int>(FLT_EVAL_METHOD));
    run<basic_f32<handler>, float, std::uint32_t>("f32");
    run<basic_f64<handler>, double, std::uint64_t>("f64");
    return 0;
}
