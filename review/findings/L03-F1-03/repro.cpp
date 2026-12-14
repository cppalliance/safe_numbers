// L03-F1-03: i64 converts to float (the conversion template of the signed types is constrained
// with std::is_signed_v), and the range test of that conversion evaluates
// static_cast<std::int64_t>(std::numeric_limits<float>::max()), a floating to integer conversion
// whose value is out of range: undefined behavior (C.CONV.TARGETS.1 (c)).
//
// Oracles:
// 1. Runtime, in a forked child: converting the in-range value 5 must return 5.0f. A sanitizer
//    report, a trap or an exception is a violation.
// 2. Constant evaluation, which rejects core-language undefined behavior: the conversion of 5 to
//    float must be a constant expression, as the same conversion to int32_t and to double is.
//
// If the conversion no longer compiles the contract holds (C.CONV.TARGETS.1 (a), (b)).

#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/exit_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

template <class S, class F>
concept converts_to = requires(const S s) { static_cast<F>(s); };

template <class S>
auto check(const char* name) -> int
{
    if constexpr (!converts_to<S, float>)
    {
        std::printf("ok: %s does not convert to float (C.CONV.TARGETS.1)\n", name);
        return 0;
    }
    else
    {
        auto bad {0};

        // Oracle 1: runtime conversion of 5, which float represents exactly.
        const auto child {sn::run_in_child([]
        {
            const S five {sn::opaque(std::int64_t {5})};
            const auto r {static_cast<float>(five)};
            std::printf("RESULT %g\n", static_cast<double>(r));
        })};

        if (child.how != sn::child_end::returned || child.out != "RESULT 5\n")
        {
            std::printf("VIOLATION: static_cast<float>(%s{5}) did not return 5: the child process ended with: %s; "
                        "its output follows\n%s\n",
                        name, child.describe().c_str(), child.out.c_str());
            bad = 1;
        }
        else
        {
            std::printf("runtime: static_cast<float>(%s{5}) returned 5\n", name);
        }

        // Oracle 2: constant evaluation of the same conversions, value 5.
        constexpr bool to_int32 {SN_IS_CONSTANT(static_cast<std::int32_t>(S {std::int64_t {5}}))};
        constexpr bool to_double {SN_IS_CONSTANT(static_cast<double>(S {std::int64_t {5}}))};
        constexpr bool to_float {SN_IS_CONSTANT(static_cast<float>(S {std::int64_t {5}}))};

        if (!to_int32 || !to_double)
        {
            std::printf("setup problem: control conversions of %s are not constant (int32_t: %d, double: %d)\n",
                        name, static_cast<int>(to_int32), static_cast<int>(to_double));
            return 2;
        }

        if (!to_float)
        {
            std::printf("VIOLATION: static_cast<float>(%s{5}) is not a constant expression (the conversions to "
                        "int32_t and double are): its range test evaluates static_cast<std::int64_t>(FLT_MAX), "
                        "which is undefined behavior\n", name);
            bad = 1;
        }

        return bad;
    }
}

int main()
{
    const auto a {check<i64>("i64")};
    const auto b {check<sat_i64>("sat_i64")};
    if (a == 2 || b == 2)
    {
        return 2;
    }
    return (a != 0 || b != 0) ? 1 : 0;
}
