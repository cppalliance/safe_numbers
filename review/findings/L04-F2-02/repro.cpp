// L04-F2-02: a cmath wrapper whose exceptional result is reached in constant evaluation throws
// "<Category> detected in fN <cmath> function"; at runtime the same call throws
// "<Category> detected in fN <function name>".
//
// The two texts can be compared inside one program only where an exception can be caught in a
// constant expression (C++26 constexpr exceptions: GCC 16 with -std=c++26, see run.sh). Without
// that feature the program reports that the comparison is not available and returns 0.

#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <type_traits>

using namespace boost::safe_numbers;

#if defined(__cpp_constexpr_exceptions) && __cpp_constexpr_exceptions >= 202411L

struct text
{
    std::array<char, 128> s {};
    int kind {}; // 0 no exception, 1 overflow_error, 2 underflow_error, 3 domain_error, 4 other
};

template <typename F, typename... Args>
constexpr auto capture(F f, Args... args) -> text
{
    text t {};
    auto fill = [&t](const char* w)
    {
        for (std::size_t i {}; w[i] != '\0' && i + 1 < t.s.size(); ++i)
        {
            t.s[i] = w[i];
        }
    };
    try
    {
        static_cast<void>(f(args...));
    }
    catch (const std::overflow_error& e) { t.kind = 1; fill(e.what()); }
    catch (const std::underflow_error& e) { t.kind = 2; fill(e.what()); }
    catch (const std::domain_error& e) { t.kind = 3; fill(e.what()); }
    catch (const std::exception& e) { t.kind = 4; fill(e.what()); }
    return t;
}

// true iff the capture is a constant expression (the std:: function folds for this argument)
template <auto F>
concept constant = requires { typename std::integral_constant<int, ((void)F(), 0)>; };

static int n_compared {};
static int n_differ {};
static int n_not_constant {};
static bool setup_problem {};

static void report(const char* label, const bool is_constant, const text& ce, const text& rt, const bool control)
{
    if (!is_constant)
    {
        ++n_not_constant;
        return;
    }
    ++n_compared;
    if (ce.kind == 0 || ce.kind != rt.kind)
    {
        std::printf("SETUP: %s: exception type differs or no exception (constant %d, runtime %d)\n", label, ce.kind, rt.kind);
        setup_problem = true;
        return;
    }
    const bool same {std::strcmp(ce.s.data(), rt.s.data()) == 0};
    if (control)
    {
        if (!same)
        {
            std::printf("SETUP: control %s differs\n", label);
            setup_problem = true;
        }
        return;
    }
    if (!same)
    {
        ++n_differ;
        std::printf("VIOLATION: %s: what() in constant evaluation is \"%s\", at runtime \"%s\"\n", label, ce.s.data(), rt.s.data());
    }
}

#define CASE1(label, T, A, EXPR, CONTROL)                                                          \
    do                                                                                             \
    {                                                                                              \
        constexpr auto op {[](const T x) { return EXPR; }};                                        \
        constexpr bool is_ce {constant<[] { return capture([](const T x) { return EXPR; }, T {A}); }>}; \
        text ce {};                                                                                \
        if constexpr (is_ce)                                                                       \
        {                                                                                          \
            constexpr auto c {capture([](const T x) { return EXPR; }, T {A})};                     \
            ce = c;                                                                                \
        }                                                                                          \
        const auto rt {capture(op, T {sn::opaque(A)})};                                            \
        report(label, is_ce, ce, rt, CONTROL);                                                     \
    } while (false)

#define CASE2(label, T, A, Bv, EXPR, CONTROL)                                                      \
    do                                                                                             \
    {                                                                                              \
        constexpr auto op {[](const T x, const T y) { return EXPR; }};                             \
        constexpr bool is_ce {constant<[] { return capture([](const T x, const T y) { return EXPR; }, T {A}, T {Bv}); }>}; \
        text ce {};                                                                                \
        if constexpr (is_ce)                                                                       \
        {                                                                                          \
            constexpr auto c {capture([](const T x, const T y) { return EXPR; }, T {A}, T {Bv})};  \
            ce = c;                                                                                \
        }                                                                                          \
        const auto rt {capture(op, T {sn::opaque(A)}, T {sn::opaque(Bv)})};                        \
        report(label, is_ce, ce, rt, CONTROL);                                                     \
    } while (false)

template <typename T, typename B>
void run(const char* tname)
{
    constexpr B inf {std::numeric_limits<B>::infinity()};
    constexpr B qnan {std::numeric_limits<B>::quiet_NaN()};
    constexpr B one {1};
    static_cast<void>(tname);

    #define L(s) (std::is_same_v<B, float> ? "f32 " s : "f64 " s)
    CASE1(L("fabs(+inf)"), T, inf, fabs(x), false);
    CASE1(L("fabs(-inf)"), T, -inf, fabs(x), false);
    CASE1(L("fabs(NaN)"), T, qnan, fabs(x), false);
    CASE1(L("abs(-inf)"), T, -inf, abs(x), false);
    CASE1(L("floor(+inf)"), T, inf, floor(x), false);
    CASE1(L("floor(-inf)"), T, -inf, floor(x), false);
    CASE1(L("ceil(NaN)"), T, qnan, ceil(x), false);
    CASE1(L("trunc(-inf)"), T, -inf, trunc(x), false);
    CASE1(L("round(+inf)"), T, inf, round(x), false);
    CASE2(L("copysign(+inf, -1)"), T, inf, -one, copysign(x, y), false);
    CASE2(L("copysign(+inf, 1)"), T, inf, one, copysign(x, y), false);
    // other wrappers: compared where the compiler folds them
    CASE1(L("sqrt(-1)"), T, -one, sqrt(x), false);
    CASE1(L("log(0)"), T, B {0}, log(x), false);
    CASE1(L("nearbyint(+inf)"), T, inf, nearbyint(x), false);
    CASE1(L("rint(-inf)"), T, -inf, rint(x), false);
    CASE2(L("fmax(+inf, +inf)"), T, inf, inf, fmax(x, y), false);
    CASE2(L("fmin(-inf, -inf)"), T, -inf, -inf, fmin(x, y), false);
    CASE2(L("fdim(+inf, 0)"), T, inf, B {0}, fdim(x, y), false);
    // controls: the arithmetic operators use one text in both contexts
    CASE2(L("+inf + 1 (control)"), T, inf, one, x + y, true);
    CASE2(L("NaN * 1 (control)"), T, qnan, one, x * y, true);
    #undef L
}

int main()
{
    run<f32, float>("f32");
    run<f64, double>("f64");
    std::printf("compared %d calls that are constant expressions up to the throw (%d others are not constant here): %d differ\n",
                n_compared, n_not_constant, n_differ);
    if (setup_problem || n_compared < 4)
    {
        return 2;
    }
    return n_differ != 0 ? 1 : 0;
}

#else

int main()
{
    std::printf("not available: this compiler and standard mode cannot catch an exception in a constant expression\n");
    return 0;
}

#endif
