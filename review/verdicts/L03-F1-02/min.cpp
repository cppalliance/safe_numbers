// L03-F1-02 validator minimization. No harness headers, literal expected values.
//
// Tokens: 2^64 = 18446744073709551616, 2^64 + 1 = ...617, 2^64 + 255 = ...871.
// C.CONV.LIT.1 / .2: a literal above the target maximum throws std::overflow_error,
// and is a compile error in a constant expression. Returns 1 on a violation.
//
// -DMIN_CONTROLS_ONLY drops the tokens of 2^64 or more (for compilers that reject them).

#include <boost/safe_numbers/literals.hpp>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

#ifndef MIN_CONTROLS_ONLY
// Promised: "an out-of-range value produces a compile error" (literals.adoc:128)
constexpr u8 const_u8 {18446744073709551871_u8};
constexpr i64 const_i64 {18446744073709551617_i64};
#endif

namespace
{

int violations {0};

template <class F>
void must_throw(const char* what, F f)
{
    try
    {
        const auto v {static_cast<long long>(f())};
        ++violations;
        std::printf("VIOLATION: %s returned %lld, no exception\n", what, v);
    }
    catch (const std::overflow_error&)
    {
        std::printf("ok: %s threw std::overflow_error\n", what);
    }
}

} // namespace

int main()
{
    // Controls: the largest token unsigned long long can hold, and the first out-of-range values
    must_throw("256_u8", [] { return static_cast<std::uint8_t>(256_u8); });
    must_throw("18446744073709551615_u8", [] { return static_cast<std::uint8_t>(18446744073709551615_u8); });
    must_throw("9223372036854775808_i64", [] { return static_cast<std::int64_t>(9223372036854775808_i64); });
    if (static_cast<std::uint8_t>(255_u8) != 255)
    {
        ++violations;
        std::printf("VIOLATION: 255_u8 is not 255\n");
    }

#ifndef MIN_CONTROLS_ONLY
    must_throw("18446744073709551871_u8 (2^64 + 255)", [] { return static_cast<std::uint8_t>(18446744073709551871_u8); });
    must_throw("18446744073709551616_u8 (2^64)", [] { return static_cast<std::uint8_t>(18446744073709551616_u8); });
    must_throw("18446744073709551616_u16 (2^64)", [] { return static_cast<std::uint16_t>(18446744073709551616_u16); });
    must_throw("18446744073709551616_u32 (2^64)", [] { return static_cast<std::uint32_t>(18446744073709551616_u32); });
    must_throw("18446744073709551617_i8 (2^64 + 1)", [] { return static_cast<std::int8_t>(18446744073709551617_i8); });
    must_throw("18446744073709551617_i16 (2^64 + 1)", [] { return static_cast<std::int16_t>(18446744073709551617_i16); });
    must_throw("18446744073709551617_i32 (2^64 + 1)", [] { return static_cast<std::int32_t>(18446744073709551617_i32); });
    must_throw("18446744073709551617_i64 (2^64 + 1)", [] { return static_cast<std::int64_t>(18446744073709551617_i64); });
    must_throw("0x10000000000000001_i64 (2^64 + 1, hex)", [] { return static_cast<std::int64_t>(0x10000000000000001_i64); });

    std::printf("constant expressions accepted: const_u8 = %u, const_i64 = %lld\n",
                static_cast<unsigned>(static_cast<std::uint8_t>(const_u8)),
                static_cast<long long>(static_cast<std::int64_t>(const_i64)));
    ++violations;
    std::printf("VIOLATION: out-of-range literals were accepted in constant expressions\n");
#endif

    if (violations != 0)
    {
        std::printf("%d violations\n", violations);
        return 1;
    }

    std::printf("ok\n");
    return 0;
}
