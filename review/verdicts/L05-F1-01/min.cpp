// L05-F1-01 validator minimization.
//
// cl.exe: uses the library as shipped (this is the MSVC confirmation test).
// GCC/Clang: the real detail/config.hpp is included first, then only the two values that
// select the Windows multiplication branch are set to what cl.exe computes. This is a
// simulation of the branch selection, not an MSVC run.
//   -DSN_AS_SHIPPED  control: no override, host builtin path
//   -DSN_X86         use the _M_IX86 macro instead of the _M_AMD64 one

#include <boost/safe_numbers/detail/config.hpp>

#if (!defined(_MSC_VER) || defined(__clang__)) && !defined(SN_AS_SHIPPED)
#  undef BOOST_SAFE_NUMBERS_HAS_BUILTIN
#  define BOOST_SAFE_NUMBERS_HAS_BUILTIN(x) 0
#  ifdef SN_X86
#    define BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN
#  else
#    define BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN
#  endif
#endif

#include <boost/safe_numbers/signed_integers.hpp>
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

// The handler of doc/modules/ROOT/pages/policies.adoc:145-155
struct wrapping_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

// What the last on_error call received
static int calls {0};
static long long seen_value {0};
static error_kind seen_kind {};

// Records its arguments and returns a value unrelated to the fallback
struct recording_handler
{
    template <typename T>
    auto on_error(const error_kind kind, const T value, const char*) const noexcept -> T
    {
        ++calls;
        seen_value = static_cast<long long>(value);
        seen_kind = kind;
        return static_cast<T>(77);
    }
};

using wrap_i64 = basic_i64<wrapping_handler>;
using rec_i64 = basic_i64<recording_handler>;
using wrap_i32 = basic_i32<wrapping_handler>;

// Constant evaluation delivers the wrapped products
static_assert(wrap_i64 {INT64_MAX} * wrap_i64 {2} == wrap_i64 {-2});
static_assert(wrap_i64 {INT64_C(-3037000500)} * wrap_i64 {INT64_C(3037000500)} == wrap_i64 {INT64_C(9223372036709301616)});

int main()
{
    auto bad {0};

    volatile std::int64_t v_max {INT64_MAX};
    volatile std::int64_t v_two {2};
    volatile std::int64_t v_neg {INT64_C(-3037000500)};
    volatile std::int64_t v_pos {INT64_C(3037000500)};
    volatile std::int32_t v_max32 {INT32_MAX};
    volatile std::int32_t v_two32 {2};

    // (2^63 - 1) * 2 = 2^64 - 2, which is -2 modulo 2^64
    const auto r1 {static_cast<std::int64_t>(wrap_i64 {v_max} * wrap_i64 {v_two})};
    if (r1 != INT64_C(-2))
    {
        ++bad;
        std::printf("VIOLATION: wrap_i64{INT64_MAX} * wrap_i64{2} == %lld, expected -2\n", static_cast<long long>(r1));
    }

    // -3037000500 * 3037000500 = -9223372037000250000, which is 9223372036709301616 modulo 2^64
    const auto r2 {static_cast<std::int64_t>(wrap_i64 {v_neg} * wrap_i64 {v_pos})};
    if (r2 != INT64_C(9223372036709301616))
    {
        ++bad;
        std::printf("VIOLATION: wrap_i64{-3037000500} * wrap_i64{3037000500} == %lld, expected 9223372036709301616\n", static_cast<long long>(r2));
    }

    // Compound assignment takes the same path
    wrap_i64 acc {v_max};
    acc *= wrap_i64 {v_two};
    if (static_cast<std::int64_t>(acc) != INT64_C(-2))
    {
        ++bad;
        std::printf("VIOLATION: wrap_i64{INT64_MAX} *= wrap_i64{2} stores %lld, expected -2\n", static_cast<long long>(static_cast<std::int64_t>(acc)));
    }

    // The value argument of on_error itself (C.HANDLER.FALLBACK.1 (a))
    const auto r3 {static_cast<std::int64_t>(rec_i64 {v_max} * rec_i64 {v_two})};
    if (calls != 1 || seen_kind != error_kind::overflow || r3 != INT64_C(77))
    {
        ++bad;
        std::printf("VIOLATION: handler protocol: calls=%d kind_is_overflow=%d result=%lld\n",
                    calls, static_cast<int>(seen_kind == error_kind::overflow), static_cast<long long>(r3));
    }
    if (seen_value != -2LL)
    {
        ++bad;
        std::printf("VIOLATION: on_error received fallback %lld for INT64_MAX * 2, expected -2\n", seen_value);
    }

    // Control: the 32 bit handler type through the same preprocessor branch
    const auto c32 {static_cast<std::int32_t>(wrap_i32 {v_max32} * wrap_i32 {v_two32})};
    if (c32 != -2)
    {
        ++bad;
        std::printf("VIOLATION: wrap_i32{INT32_MAX} * wrap_i32{2} == %d, expected -2\n", static_cast<int>(c32));
    }

    // Control: a representable product is exact and does not call the handler
    calls = 0;
    const auto ok {static_cast<std::int64_t>(rec_i64 {v_pos} * rec_i64 {v_two})};
    if (ok != INT64_C(6074001000) || calls != 0)
    {
        ++bad;
        std::printf("VIOLATION: representable product: result=%lld calls=%d\n", static_cast<long long>(ok), calls);
    }

    if (bad == 0)
    {
        std::printf("ok: every i64 handler product and fallback equals wrap(R)\n");
    }

    return bad == 0 ? 0 : 1;
}
