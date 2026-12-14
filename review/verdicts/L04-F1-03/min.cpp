// L04-F1-03 minimized (validator's own reproduction, no harness headers).
// With no switch this is the violating case: basic_i32<wrapping_handler>{10} / {0} with
// constant operands in runtime code. Run from the repo root:
//
//   review/harness/bin/sn-cxx gcc-ca review/verdicts/L04-F1-03/min.cpp -o /tmp/min
//       violation: build error "signed division by zero" (signed_integer_basis.hpp:2229)
//   review/harness/bin/sn-cxx clang-O2 review/verdicts/L04-F1-03/min.cpp -o /tmp/min -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
//       violation: link error, undefined _compile_assert_fail_18
//   review/harness/bin/sn-cxx gcc-O2 review/verdicts/L04-F1-03/min.cpp -o /tmp/min && /tmp/min
//       macro off: builds, prints "ok", exit 0 (the result is the literal 10)
//
// Contract (C.CA.EXEMPT.1): every form builds for a handler type, macro on or off, and
// 10 / 0 and 10 % 0 yield 10 (the handler gets the dividend and returns it).
// Optional switches: one FORM_* picks another form, TYPE_* another operand type.
// TYPE_THROWING_I32 is the liveness control: it must NOT build with the macro on at -O2.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>

#if !defined(FORM_CONSTEXPR_DIV) && !defined(FORM_CONSTEXPR_MOD) && !defined(FORM_RUNTIME_DIV) \
    && !defined(FORM_RUNTIME_MOD) && !defined(FORM_LITERAL_DIVISOR) && !defined(FORM_RUNTIME_OPERANDS) \
    && !defined(FORM_NONZERO)
#define FORM_RUNTIME_DIV
#endif

using namespace boost::safe_numbers;

// The documented wrapping handler (policies.adoc): returns the fallback value
struct wrapping_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

#if defined(TYPE_U32)
using basis = std::uint32_t;
using num = basic_u32<wrapping_handler>;
#elif defined(TYPE_I8)
using basis = std::int8_t;
using num = basic_i8<wrapping_handler>;
#elif defined(TYPE_I64)
using basis = std::int64_t;
using num = basic_i64<wrapping_handler>;
#elif defined(TYPE_I128)
using basis = boost::int128::int128;
using num = basic_i128<wrapping_handler>;
#elif defined(TYPE_THROWING_I32)
using basis = std::int32_t;
using num = i32;
#else
using basis = std::int32_t;
using num = basic_i32<wrapping_handler>;
#endif

constexpr basis ten {static_cast<basis>(10)};
constexpr basis three {static_cast<basis>(3)};
constexpr basis one {static_cast<basis>(1)};
constexpr basis zero {static_cast<basis>(0)};

#if defined(FORM_LITERAL_DIVISOR)
// Runtime dividend, literal zero divisor
[[gnu::noinline]] auto div_by_literal_zero(const num x) -> num
{
    return x / num {zero};
}
#endif

int main()
{
    auto ok {true};

#if defined(FORM_CONSTEXPR_DIV)
    constexpr num q {num {ten} / num {zero}};
    static_assert(static_cast<basis>(q) == ten);
#elif defined(FORM_CONSTEXPR_MOD)
    constexpr num m {num {ten} % num {zero}};
    static_assert(static_cast<basis>(m) == ten);
#elif defined(FORM_RUNTIME_DIV)
    const num a {ten};
    const num b {zero};
    const auto q {a / b};
    ok = static_cast<basis>(q) == ten;
#elif defined(FORM_RUNTIME_MOD)
    const num a {ten};
    const num b {zero};
    const auto m {a % b};
    ok = static_cast<basis>(m) == ten;
#elif defined(FORM_LITERAL_DIVISOR)
    volatile int v {10};
    const auto q {div_by_literal_zero(num {static_cast<basis>(static_cast<int>(v))})};
    ok = static_cast<basis>(q) == ten;
#elif defined(FORM_RUNTIME_OPERANDS)
    // Neither operand is a compile-time constant: the handler result is the dividend
    volatile int v {10};
    volatile int z {0};
    const num a {static_cast<basis>(static_cast<int>(v))};
    const num b {static_cast<basis>(static_cast<int>(z))};
    ok = static_cast<basis>(a / b) == ten && static_cast<basis>(a % b) == ten;
#elif defined(FORM_NONZERO)
    // Control: 10 / 3 == 3 and 10 % 3 == 1, constant and runtime-code forms
    constexpr num cq {num {ten} / num {three}};
    constexpr num cm {num {ten} % num {three}};
    static_assert(static_cast<basis>(cq) == three);
    static_assert(static_cast<basis>(cm) == one);
    const num a {ten};
    const num b {three};
    ok = static_cast<basis>(a / b) == three && static_cast<basis>(a % b) == one;
#endif

    if (!ok)
    {
        std::printf("VIOLATION: wrong value\n");
        return 1;
    }
    std::printf("ok\n");
    return 0;
}
