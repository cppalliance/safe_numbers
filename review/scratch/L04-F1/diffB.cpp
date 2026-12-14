// L04-F1 bounded differential: bounded_uint / bounded_int in constant evaluation vs runtime vs an
// independent reference (__int128 arithmetic, C.BOUNDED.ARITH.2 exception rule).
// GCC -std=c++26 only (constexpr exceptions), so the constant side can evaluate erroring inputs.

#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <stdexcept>

using namespace boost::safe_numbers;

// form: 0 value, 1 overflow_error, 2 underflow_error, 3 domain_error, 9 other exception
struct enc
{
    int form {0};
    long long value {0};

    constexpr bool operator==(const enc&) const = default;
};

template <class F>
constexpr enc guarded(F f)
{
    try
    {
        return enc {0, static_cast<long long>(f())};
    }
    catch (const std::overflow_error&)
    {
        return enc {1, 0};
    }
    catch (const std::underflow_error&)
    {
        return enc {2, 0};
    }
    catch (const std::domain_error&)
    {
        return enc {3, 0};
    }
    catch (...)
    {
        return enc {9, 0};
    }
}

// op: 0 + 1 - 2 * 3 / 4 % 5 ++ 6 -- 7 unary minus 8 compound += 9 compound *= 10 post++ value 11 narrow to 8 bits
template <class B, bool Signed>
constexpr enc apply(const int op, const long long a, const long long b)
{
    using U = typename B::basis_type::basis_type;
    return guarded([&]() -> long long
    {
        B x {static_cast<U>(a)};
        const B y {static_cast<U>(b)};
        switch (op)
        {
            case 0:
                return static_cast<long long>(static_cast<U>(x + y));
            case 1:
                return static_cast<long long>(static_cast<U>(x - y));
            case 2:
                return static_cast<long long>(static_cast<U>(x * y));
            case 3:
                return static_cast<long long>(static_cast<U>(x / y));
            case 4:
                return static_cast<long long>(static_cast<U>(x % y));
            case 5:
                ++x;
                return static_cast<long long>(static_cast<U>(x));
            case 6:
                --x;
                return static_cast<long long>(static_cast<U>(x));
            case 7:
                if constexpr (Signed)
                {
                    return static_cast<long long>(static_cast<U>(-x));
                }
                else
                {
                    return static_cast<long long>(static_cast<U>(x));
                }
            case 8:
                x += y;
                return static_cast<long long>(static_cast<U>(x));
            case 9:
                x *= y;
                return static_cast<long long>(static_cast<U>(x));
            case 10:
                x++;
                return static_cast<long long>(static_cast<U>(x));
            default:
                if constexpr (Signed)
                {
                    return static_cast<long long>(static_cast<std::int8_t>(x));
                }
                else
                {
                    return static_cast<long long>(static_cast<std::uint8_t>(x));
                }
        }
    });
}

// Reference: exact result, basis range first (overflow / underflow), then the domain (domain_error)
template <class B, bool Signed>
enc reference(const int op, const long long a, const long long b, const long long lo, const long long hi)
{
    using U = typename B::basis_type::basis_type;
    const __int128 bmin {std::numeric_limits<U>::min()};
    const __int128 bmax {std::numeric_limits<U>::max()};
    __int128 r {0};
    switch (op)
    {
        case 0:
        case 8:
            r = static_cast<__int128>(a) + b;
            break;
        case 1:
            r = static_cast<__int128>(a) - b;
            break;
        case 2:
        case 9:
            r = static_cast<__int128>(a) * b;
            break;
        case 3:
        case 4:
            if (b == 0)
            {
                return enc {3, 0};
            }
            if (Signed && a == bmin && b == -1)
            {
                return enc {1, 0};
            }
            r = op == 3 ? static_cast<__int128>(a) / b : static_cast<__int128>(a) % b;
            break;
        case 5:
        case 10:
            r = static_cast<__int128>(a) + 1;
            break;
        case 6:
            r = static_cast<__int128>(a) - 1;
            break;
        case 7:
            r = Signed ? -static_cast<__int128>(a) : static_cast<__int128>(a);
            break;
        default:
            // Narrowing conversion: domain_error when the value does not fit 8 bits
            if (a > (Signed ? 127 : 255) || a < (Signed ? -128 : 0))
            {
                return enc {3, 0};
            }
            return enc {0, a};
    }
    if (r > bmax)
    {
        return enc {1, 0};
    }
    if (r < bmin)
    {
        return enc {2, 0};
    }
    if (r > hi || r < lo)
    {
        return enc {3, 0};
    }
    return enc {0, static_cast<long long>(r)};
}

static long g_bad {0};
static long g_cases {0};
static long g_ref_bad {0};

constexpr int n_ops {12};

// Values: every value of a small domain, or a spread of a large one
template <long long Lo, long long Hi, std::size_t N>
constexpr auto values()
{
    std::array<long long, N> v {};
    const unsigned long long span {static_cast<unsigned long long>(Hi) - static_cast<unsigned long long>(Lo)};
    for (std::size_t i {0}; i < N; ++i)
    {
        if (span < N)
        {
            v[i] = Lo + static_cast<long long>(i % (span + 1));
        }
        else if (i < N / 4)
        {
            v[i] = Lo + static_cast<long long>(i);
        }
        else if (i < N / 2)
        {
            v[i] = Hi - static_cast<long long>(i - N / 4);
        }
        else
        {
            // spread, plus values around zero when the domain holds it
            const unsigned long long step {span / (N / 2)};
            v[i] = static_cast<long long>(static_cast<unsigned long long>(Lo) + step * (i - N / 2));
            if (i % 8 == 0 && Lo <= -2 && Hi >= 2)
            {
                v[i] = static_cast<long long>(i % 5) - 2;
            }
        }
    }
    return v;
}

template <class B, bool Signed, long long Lo, long long Hi, std::size_t N>
constexpr auto fill()
{
    constexpr auto v {values<Lo, Hi, N>()};
    std::array<enc, N * N * n_ops> out {};
    for (std::size_t i {0}; i < N; ++i)
    {
        for (std::size_t j {0}; j < N; ++j)
        {
            for (int op {0}; op < n_ops; ++op)
            {
                out[(i * N + j) * n_ops + static_cast<std::size_t>(op)] = apply<B, Signed>(op, v[i], v[j]);
            }
        }
    }
    return out;
}

template <class B, bool Signed, long long Lo, long long Hi, std::size_t N>
void run(const char* name)
{
    static constexpr auto ct {fill<B, Signed, Lo, Hi, N>()};
    static constexpr auto v {values<Lo, Hi, N>()};
    long bad {0};
    long ref_bad {0};
    for (std::size_t i {0}; i < N; ++i)
    {
        for (std::size_t j {0}; j < N; ++j)
        {
            for (int op {0}; op < n_ops; ++op)
            {
                const enc c {ct[(i * N + j) * n_ops + static_cast<std::size_t>(op)]};
                const enc r {apply<B, Signed>(sn::opaque(op), sn::opaque(v[i]), sn::opaque(v[j]))};
                const enc x {reference<B, Signed>(op, v[i], v[j], Lo, Hi)};
                ++g_cases;
                if (!(c == r))
                {
                    ++bad;
                    if (bad <= 6)
                    {
                        std::printf("MISMATCH %s op=%d a=%lld b=%lld: constant form=%d value=%lld, runtime form=%d value=%lld\n", name, op,
                                    v[i], v[j], c.form, c.value, r.form, r.value);
                    }
                }
                if (!(r == x))
                {
                    ++ref_bad;
                    if (ref_bad <= 6)
                    {
                        std::printf("REFDIFF %s op=%d a=%lld b=%lld: runtime form=%d value=%lld, reference form=%d value=%lld\n", name, op,
                                    v[i], v[j], r.form, r.value, x.form, x.value);
                    }
                }
            }
        }
    }
    std::printf("%-40s cases=%zu ct_vs_rt=%ld rt_vs_reference=%ld\n", name, N * N * n_ops, bad, ref_bad);
    g_bad += bad;
    g_ref_bad += ref_bad;
}

int main()
{
#if SN_B == 1
    run<bounded_uint<10U, 200U>, false, 10, 200, 191>("bounded_uint<10,200>");
#elif SN_B == 2
    run<bounded_uint<0U, 255U>, false, 0, 255, 256>("bounded_uint<0,255>");
#elif SN_B == 3
    run<bounded_uint<1U, 255U>, false, 1, 255, 255>("bounded_uint<1,255>");
    run<bounded_uint<0U, 254U>, false, 0, 254, 255>("bounded_uint<0,254>");
#elif SN_B == 4
    run<bounded_int<-100, 100>, true, -100, 100, 201>("bounded_int<-100,100>");
#elif SN_B == 5
    run<bounded_int<-128, 127>, true, -128, 127, 256>("bounded_int<-128,127>");
#elif SN_B == 6
    run<bounded_int<-127, 127>, true, -127, 127, 255>("bounded_int<-127,127>");
    run<bounded_int<-128, 126>, true, -128, 126, 255>("bounded_int<-128,126>");
#elif SN_B == 7
    run<bounded_uint<1000U, 60000U>, false, 1000, 60000, 160>("bounded_uint<1000,60000>");
    run<bounded_uint<0U, 65535U>, false, 0, 65535, 160>("bounded_uint<0,65535>");
    run<bounded_int<-32768, 32767>, true, -32768, 32767, 160>("bounded_int<-32768,32767>");
#elif SN_B == 8
    run<bounded_int<-2000000000, 2000000000>, true, -2000000000LL, 2000000000LL, 160>("bounded_int<-2e9,2e9>");
    run<bounded_uint<5U, 4294967290U>, false, 5, 4294967290LL, 160>("bounded_uint<5,2^32-6>");
#elif SN_B == 9
    run<bounded_int<-9223372036854775800LL, 9223372036854775800LL>, true, -9223372036854775800LL, 9223372036854775800LL, 160>(
        "bounded_int<-(2^63-8),2^63-8>");
    run<bounded_uint<0ULL, 9223372036854775807ULL>, false, 0, 9223372036854775807LL, 160>("bounded_uint<0,2^63-1>");
#endif
    std::printf("TOTAL cases=%ld ct_vs_rt=%ld rt_vs_reference=%ld\n", g_cases, g_bad, g_ref_bad);
    return (g_bad == 0 && g_ref_bad == 0) ? 0 : 1;
}
