// Probe for x87 builds: results whose extended-precision value lies just beyond max but rounds
// to max. Counts what the handler type reports and whether the report agrees with the value.
// Build with -fsanitize=unreachable -fsanitize-trap=unreachable to trap on BOOST_SAFE_NUMBERS_UNREACHABLE.
#include <boost/safe_numbers/floats.hpp>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <random>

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

template <typename B>
__attribute__((noinline)) static void hide(B& v)
{
    volatile B x {v};
    v = x;
}

template <typename H, typename B>
static void run(const char* name)
{
    std::mt19937_64 gen {1212};
    std::uniform_real_distribution<long double> unit {0.0L, 1.0L};
    const long double max {std::numeric_limits<B>::max()};
    const long double half_ulp {std::ldexp(1.0L, std::numeric_limits<B>::max_exponent - std::numeric_limits<B>::digits - 1)};
    long n_plain {};
    long n_effect2 {};
    long n_silent_inf {};
    long n_other {};
    long n_band {};
    for (int i {}; i < 400000; ++i)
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
        hide(a);
        hide(b);
        volatile long double la {a};
        volatile long double lb {b};
        const long double exact {op == 0 ? la + lb : op == 1 ? la - lb : op == 2 ? la * lb : la / lb};
        const long double mag {exact < 0 ? -exact : exact};
        if (!(mag > max && mag < max + half_ulp))
        {
            continue;
        }
        ++n_band;
        const H x {a};
        const H y {b};
        g_calls = 0;
        H r {};
        switch (op)
        {
            case 0: r = x + y; break;
            case 1: r = x - y; break;
            case 2: r = x * y; break;
            default: r = x / y; break;
        }
        B rv {};
        std::memcpy(&rv, &r, sizeof(rv));
        const bool finite {rv <= std::numeric_limits<B>::max() && rv >= std::numeric_limits<B>::lowest()};
        if (g_calls == 0 && finite)
        {
            ++n_plain;
        }
        else if (g_calls == 1 && finite && (g_kind == error_kind::overflow || g_kind == error_kind::underflow))
        {
            ++n_effect2;
        }
        else if (g_calls == 0 && !finite)
        {
            ++n_silent_inf;
        }
        else
        {
            ++n_other;
            if (n_other <= 3)
            {
                std::printf("OTHER: %s op %d a=%La b=%La calls=%d kind=%d finite=%d\n", name, op, la, lb, g_calls, static_cast<int>(g_kind), static_cast<int>(finite));
            }
        }
    }
    std::printf("%s: band cases %ld: no error and finite %ld; error reported with a finite value (documented x87 effect) %ld; "
                "non-finite without error %ld; other %ld\n", name, n_band, n_plain, n_effect2, n_silent_inf, n_other);
}

int main()
{
    std::printf("FLT_EVAL_METHOD=%d\n", static_cast<int>(FLT_EVAL_METHOD));
    run<basic_f32<handler>, float>("f32");
    run<basic_f64<handler>, double>("f64");
    return 0;
}
