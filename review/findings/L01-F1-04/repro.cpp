// L01-F1-04: to_chars is documented constexpr, but in base 2 a value that uses every bit of its
// type (unsigned >= 2^(N-1), or the signed minimum) is not a constant expression on Clang.
// Boost.Charconv's to_chars_integer_impl fills a local char buffer[N] from the back with
// "*end-- = digit": after the N-th digit, end points one element before the buffer, which is
// undefined pointer arithmetic. Clang's constant evaluator rejects it; GCC's accepts it.
// (C.CHARCONV.TO.1)

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include "oracle/constexpr_probe.hpp"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <system_error>

using namespace boost::safe_numbers;

// Number of characters to_chars writes for T{raw} in base, or -1 on error
template <class T, class B>
constexpr auto digits_written(const B raw, const int base) -> int
{
    char buf[140] {};
    const auto r {boost::charconv::to_chars(buf, buf + 139, T {raw}, base)};
    return r.ec == std::errc {} ? static_cast<int>(r.ptr - buf) : -1;
}

auto report(const char* what, const bool is_constant, const int runtime_len, const int want_len) -> int
{
    if (runtime_len != want_len)
    {
        std::printf("unexpected: runtime %s wrote %d characters, expected %d\n", what, runtime_len, want_len);
        return 0;
    }

    if (!is_constant)
    {
        std::printf("VIOLATION: %s is not a constant expression (the runtime call writes %d characters)\n",
                    what, runtime_len);
        return 1;
    }

    std::printf("ok: %s is a constant expression\n", what);
    return 0;
}

// Build with -DSN_SHOW_DIAGNOSTIC to see the compiler's own note for one of the rejected calls
#ifdef SN_SHOW_DIAGNOSTIC
static_assert(digits_written<u8, std::uint8_t>(255, 2) == 8);
#endif

#define CHECK(T, B, raw, base, want_len) \
    report("to_chars(" #T "{" #raw "}, base " #base ")", SN_IS_CONSTANT(digits_written<T, B>(raw, base)), \
           digits_written<T, B>(raw, base), want_len)

int main()
{
    auto bad {0};

    // Controls: other bases, and base 2 values with the top bit clear
    bad |= CHECK(u8, std::uint8_t, 255, 10, 3);
    bad |= CHECK(u8, std::uint8_t, 255, 16, 2);
    bad |= CHECK(u8, std::uint8_t, 127, 2, 7);
    bad |= CHECK(i8, std::int8_t, -127, 2, 8);
    bad |= CHECK(u64, std::uint64_t, UINT64_MAX, 10, 20);

    // Base 2, every bit used
    bad |= CHECK(u8, std::uint8_t, 128, 2, 8);
    bad |= CHECK(u8, std::uint8_t, 255, 2, 8);
    bad |= CHECK(i8, std::int8_t, -128, 2, 9);
    bad |= CHECK(u16, std::uint16_t, 32768, 2, 16);
    bad |= CHECK(i16, std::int16_t, -32768, 2, 17);
    bad |= CHECK(u32, std::uint32_t, 0x80000000U, 2, 32);
    bad |= CHECK(i32, std::int32_t, INT32_MIN, 2, 33);
    bad |= CHECK(u64, std::uint64_t, UINT64_MAX, 2, 64);
    bad |= CHECK(i64, std::int64_t, INT64_MIN, 2, 65);
    bad |= CHECK(u128, boost::int128::uint128, (boost::int128::uint128 {UINT64_MAX, UINT64_MAX}), 2, 128);
    bad |= CHECK(i128, boost::int128::int128, (boost::int128::int128 {INT64_MIN, 0}), 2, 129);
    bad |= CHECK(sat_u8, std::uint8_t, 200, 2, 8);

    return bad;
}
