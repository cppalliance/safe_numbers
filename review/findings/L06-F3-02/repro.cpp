// L06-F3-02: bounded_int converts to float, double and long double (its conversion template is
// constrained with std::is_signed_v). For a floating target narrower than the basis type, the
// range test computes static_cast<underlying>(std::numeric_limits<float>::max()), a floating to
// integer conversion whose value is out of range: undefined behavior (C.CONV.TARGETS.1 (c)).
//
// Oracles:
// 1. Runtime, in a forked child: converting the in-range value 5 must return 5.0f. A sanitizer
//    report, a trap or an exception is a violation.
// 2. Constant evaluation, which rejects core-language undefined behavior: the conversion of 5 to
//    float must be a constant expression, as the same conversion to int32_t and to double is.

#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/exit_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

// Basis type i64 (8 bytes), so float (4 bytes) takes the narrowing branch.
using b64 = bounded_int<-5000000000LL, 5000000000LL>;

template <class B, class F>
concept converts_to = requires(const B b) { static_cast<F>(b); };

template <class B>
auto check() -> int
{
    if constexpr (!converts_to<B, float>)
    {
        std::printf("ok: bounded_int does not convert to float (C.CONV.TARGETS.1)\n");
        return 0;
    }
    else
    {
        auto bad {0};

        // Oracle 1: runtime conversion of 5, which float represents exactly.
        const auto child {sn::run_in_child([]
        {
            const B five {sn::opaque(std::int64_t {5})};
            const auto r {static_cast<float>(five)};
            std::printf("RESULT %g\n", static_cast<double>(r));
        })};

        if (child.how != sn::child_end::returned || child.out != "RESULT 5\n")
        {
            std::printf("VIOLATION: static_cast<float>(bounded_int<-5000000000, 5000000000>{5}) did not return 5: "
                        "the child process ended with: %s; its output follows\n%s\n",
                        child.describe().c_str(), child.out.c_str());
            bad = 1;
        }
        else
        {
            std::printf("runtime: static_cast<float>(bounded_int<-5000000000, 5000000000>{5}) returned 5\n");
        }

        // Oracle 2: constant evaluation of the same conversions, value 5.
        constexpr bool to_int32 {SN_IS_CONSTANT(static_cast<std::int32_t>(B {std::int64_t {5}}))};
        constexpr bool to_double {SN_IS_CONSTANT(static_cast<double>(B {std::int64_t {5}}))};
        constexpr bool to_float {SN_IS_CONSTANT(static_cast<float>(B {std::int64_t {5}}))};

        if (!to_int32 || !to_double)
        {
            std::printf("setup problem: control conversions are not constant (int32_t: %d, double: %d)\n",
                        static_cast<int>(to_int32), static_cast<int>(to_double));
            return 2;
        }

        if (!to_float)
        {
            std::printf("VIOLATION: static_cast<float>(bounded_int<-5000000000, 5000000000>{5}) is not a constant "
                        "expression (the conversions to int32_t and double are): its range test evaluates "
                        "static_cast<long long>(FLT_MAX), which is undefined behavior\n");
            bad = 1;
        }

        return bad;
    }
}

int main()
{
    return check<b64>();
}
