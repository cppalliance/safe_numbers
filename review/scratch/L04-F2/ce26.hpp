// H1: exception type and what() of an erroring operation, constant evaluation (C++26
// constexpr exceptions, GCC 16) against runtime. Prints one line per case that differs.
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <type_traits>

using namespace boost::safe_numbers;
namespace bsn = boost::safe_numbers;

struct msg_t
{
    std::array<char, 160> s {};
    int kind {0}; // -1 not constant, 0 no exception, 1 overflow, 2 underflow, 3 domain, 4 other std, 5 invalid_argument
};

template <typename F, typename... Args>
constexpr auto capture(F f, Args... args) -> msg_t
{
    msg_t m {};
    auto fill = [&m](const char* w)
    {
        std::size_t i {0};
        for (; w[i] != '\0' && i + 1 < m.s.size(); ++i)
        {
            m.s[i] = w[i];
        }
    };
    try
    {
        static_cast<void>(f(args...));
    }
    catch (const std::overflow_error& e)
    {
        m.kind = 1;
        fill(e.what());
    }
    catch (const std::underflow_error& e)
    {
        m.kind = 2;
        fill(e.what());
    }
    catch (const std::domain_error& e)
    {
        m.kind = 3;
        fill(e.what());
    }
    catch (const std::invalid_argument& e)
    {
        m.kind = 5;
        fill(e.what());
    }
    catch (const std::exception& e)
    {
        m.kind = 4;
        fill(e.what());
    }
    return m;
}

template <auto F>
concept ce_ok = requires { typename std::integral_constant<int, ((void)F(), 0)>; };

template <auto F>
constexpr auto sn_ce() -> msg_t
{
    if constexpr (ce_ok<F>)
    {
        constexpr msg_t m {F()};
        return m;
    }
    else
    {
        msg_t m {};
        m.kind = -1;
        return m;
    }
}

static int n_cases {0};
static int n_diff_type {0};
static int n_diff_msg {0};
static int n_not_const {0};
static int n_const_noerr {0};

static const char* kname(int k)
{
    switch (k)
    {
        case -1: return "not-constant";
        case 0: return "no-exception";
        case 1: return "overflow_error";
        case 2: return "underflow_error";
        case 3: return "domain_error";
        case 5: return "invalid_argument";
        default: return "other";
    }
}

static void report(const char* tname, const char* label, const msg_t& ce, const msg_t& rt)
{
    ++n_cases;
    if (ce.kind == -1)
    {
        ++n_not_const;
        #ifdef SN_VERBOSE_NC
        std::printf("NC   %-8s %-34s runtime %s \"%s\"\n", tname, label, kname(rt.kind), rt.s.data());
        #endif
        return;
    }
    if (ce.kind == 0 && rt.kind != 0)
    {
        ++n_const_noerr;
        std::printf("CONST-NOERR %-8s %-34s runtime %s \"%s\"\n", tname, label, kname(rt.kind), rt.s.data());
        return;
    }
    if (ce.kind != rt.kind)
    {
        ++n_diff_type;
        std::printf("TYPE %-8s %-34s constant %s \"%s\" | runtime %s \"%s\"\n", tname, label, kname(ce.kind), ce.s.data(), kname(rt.kind), rt.s.data());
        return;
    }
    if (std::strcmp(ce.s.data(), rt.s.data()) != 0)
    {
        ++n_diff_msg;
        std::printf("MSG  %-8s %-34s constant \"%s\" | runtime \"%s\"\n", tname, label, ce.s.data(), rt.s.data());
    }
    #ifdef SN_VERBOSE_OK
    else
    {
        std::printf("OK   %-8s %-34s %s \"%s\"\n", tname, label, kname(ce.kind), ce.s.data());
    }
    #endif
}

#define CASE2(label, op, A, B)                                                         \
    do                                                                                 \
    {                                                                                  \
        constexpr auto ce {sn_ce<[] { return capture(op, A, B); }>()};                 \
        const auto rt {capture(op, sn::opaque(A), sn::opaque(B))};                     \
        report(tname, label, ce, rt);                                                  \
    } while (false)

#define CASE1(label, op, A)                                                            \
    do                                                                                 \
    {                                                                                  \
        constexpr auto ce {sn_ce<[] { return capture(op, A); }>()};                    \
        const auto rt {capture(op, sn::opaque(A))};                                    \
        report(tname, label, ce, rt);                                                  \
    } while (false)

#define OP2(expr) [](auto x, auto y) { return (expr); }
#define OP1(expr) [](auto x) { return (expr); }

