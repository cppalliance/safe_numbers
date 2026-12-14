// L04-F1-03: with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, division or modulo of a signed handler
// type by a constant zero is diagnosed ("signed division by zero"), although handler types are
// exempt from the compile-time checks (C.CA.EXEMPT.1) and the unsigned handler types build.
// run.sh defines the macro for every config.
//   default build:      probes the constant expressions; prints "VIOLATION: ..." and returns 1
//   -DSN_RUNTIME_FORM:  adds runtime code with constant operands, which must build per the contract

#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

// The documented wrapping handler (policies.adoc): returns the fallback, never throws
struct wrapping_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

using wrap_i32 = basic_i32<wrapping_handler>;
using wrap_u32 = basic_u32<wrapping_handler>;
using wrap_i8 = basic_i8<wrapping_handler>;
using wrap_i128 = basic_i128<wrapping_handler>;

struct row
{
    const char* what;
    bool is_constant;
};

int main()
{
    auto bad {0};

    // Controls: the unsigned handler type, the signed MIN / -1 case and signed add overflow are
    // constant expressions with the macro defined
    static_assert(SN_IS_CONSTANT(wrap_u32 {10U} / wrap_u32 {0U}));
    static_assert(SN_IS_CONSTANT(wrap_u32 {10U} % wrap_u32 {0U}));
    static_assert(SN_IS_CONSTANT(wrap_i32 {INT32_MIN} / wrap_i32 {-1}));
    static_assert(SN_IS_CONSTANT(wrap_i32 {INT32_MAX} + wrap_i32 {1}));
    static_assert(SN_IS_CONSTANT(wrap_i32 {10} / wrap_i32 {3}));

    const row rows[] {
        {"basic_i32<wrapping_handler>{10} / {0}", SN_IS_CONSTANT(wrap_i32 {10} / wrap_i32 {0})},
        {"basic_i32<wrapping_handler>{10} % {0}", SN_IS_CONSTANT(wrap_i32 {10} % wrap_i32 {0})},
        {"basic_i8<wrapping_handler>{10} / {0}", SN_IS_CONSTANT(wrap_i8 {10} / wrap_i8 {0})},
        {"basic_i128<wrapping_handler>{10} / {0}",
         SN_IS_CONSTANT(wrap_i128 {boost::int128::int128 {10}} / wrap_i128 {boost::int128::int128 {0}})},
    };
    for (const auto& r : rows)
    {
        if (!r.is_constant)
        {
            std::printf("VIOLATION: %s is not a constant expression with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT defined\n",
                        r.what);
            ++bad;
        }
    }

    // Runtime operands: the handler decides the result (the dividend), with the macro on or off
    const auto q {wrap_i32 {sn::opaque(10)} / wrap_i32 {sn::opaque(0)}};
    const auto m {wrap_i32 {sn::opaque(10)} % wrap_i32 {sn::opaque(0)}};
    if (static_cast<std::int32_t>(q) != 10 || static_cast<std::int32_t>(m) != 10)
    {
        std::printf("VIOLATION: runtime handler result is %d and %d, expected 10 and 10\n",
                    static_cast<int>(static_cast<std::int32_t>(q)), static_cast<int>(static_cast<std::int32_t>(m)));
        ++bad;
    }

#ifdef SN_RUNTIME_FORM
    // Constant operands in runtime code: must build (handler types are exempt) and yield 10
    const wrap_i32 a {10};
    const wrap_i32 b {0};
    const auto q2 {a / b};
    const auto m2 {a % b};
    if (static_cast<std::int32_t>(q2) != 10 || static_cast<std::int32_t>(m2) != 10)
    {
        std::printf("VIOLATION: constant-operand handler result is wrong\n");
        ++bad;
    }
#endif

    if (bad == 0)
    {
        std::printf("ok: signed handler division by zero is not diagnosed\n");
    }
    return bad == 0 ? 0 : 1;
}
