// L03-F4-01: direct static_cast between two different safe integer types does not compile.
//
// Without SN_FORM this TU is the control: the route through the builtin type, which is the only
// one that compiles today, must build and give the right values.
// With -DSN_FORM=<1..8> it adds one direct conversion required by C.CONV.SAFE2SAFE.1 and checks
// its result: the value is preserved when the target can represent it, and a source value the
// target cannot represent must throw (any exception type; the type is not settled).
// run.sh builds every variant; a variant that does not build is the violation.

#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <cstdio>
#include <exception>
#include <limits>

#include "oracle/opaque.hpp"

using namespace boost::safe_numbers;

namespace
{

int control()
{
    auto bad {0};
    const u8 small {sn::opaque(std::uint8_t {200})};
    const u64 wide {static_cast<std::uint64_t>(small)};
    if (wide != u64 {UINT64_C(200)})
    {
        std::printf("VIOLATION: control: u8 to u64 through std::uint64_t gave a wrong value\n");
        ++bad;
    }
    const i16 neg {sn::opaque(std::int16_t {-100})};
    const i32 wide_neg {static_cast<std::int32_t>(neg)};
    if (wide_neg != i32 {-100})
    {
        std::printf("VIOLATION: control: i16 to i32 through std::int32_t gave a wrong value\n");
        ++bad;
    }
    return bad;
}

#ifdef SN_FORM

// Runs f and reports whether it threw.
template <typename F>
bool throws(F f)
{
    try
    {
        f();
    }
    catch (const std::exception&)
    {
        return true;
    }
    return false;
}

int probe()
{
    auto bad {0};
#if SN_FORM == 1
    // (a) same signedness, wider target, unsigned
    const char* what {"static_cast<u64>(u8)"};
    const u8 a {sn::opaque(std::uint8_t {200})};
    if (static_cast<u64>(a) != u64 {UINT64_C(200)})
    {
        ++bad;
    }
#elif SN_FORM == 2
    // (a) same signedness, wider target, signed
    const char* what {"static_cast<i32>(i16)"};
    const i16 a {sn::opaque(std::int16_t {-100})};
    if (static_cast<i32>(a) != i32 {-100})
    {
        ++bad;
    }
#elif SN_FORM == 3
    // (b) same signedness, narrower target, unsigned
    const char* what {"static_cast<u8>(u16)"};
    const u16 fits {sn::opaque(std::uint16_t {255})};
    const u16 too_big {sn::opaque(std::uint16_t {256})};
    if (static_cast<u8>(fits) != u8 {std::uint8_t {255}})
    {
        ++bad;
    }
    if (!throws([&] { static_cast<void>(static_cast<u8>(too_big)); }))
    {
        ++bad;
    }
#elif SN_FORM == 4
    // (b) same signedness, narrower target, signed
    const char* what {"static_cast<i8>(i64)"};
    const i64 fits {sn::opaque(std::int64_t {-128})};
    const i64 too_small {sn::opaque(std::int64_t {-129})};
    const i64 too_big {sn::opaque(std::int64_t {128})};
    if (static_cast<i8>(fits) != i8 {std::int8_t {-128}})
    {
        ++bad;
    }
    if (!throws([&] { static_cast<void>(static_cast<i8>(too_small)); }) ||
        !throws([&] { static_cast<void>(static_cast<i8>(too_big)); }))
    {
        ++bad;
    }
#elif SN_FORM == 5
    // (c) signed to unsigned
    const char* what {"static_cast<u32>(i32)"};
    const i32 fits {sn::opaque(std::int32_t {2147483647})};
    const i32 negative {sn::opaque(std::int32_t {-1})};
    if (static_cast<u32>(fits) != u32 {UINT32_C(2147483647)})
    {
        ++bad;
    }
    if (!throws([&] { static_cast<void>(static_cast<u32>(negative)); }))
    {
        ++bad;
    }
#elif SN_FORM == 6
    // (c) unsigned to signed
    const char* what {"static_cast<i32>(u32)"};
    const u32 fits {sn::opaque(std::uint32_t {UINT32_C(2147483647)})};
    const u32 too_big {sn::opaque(std::uint32_t {UINT32_C(2147483648)})};
    if (static_cast<i32>(fits) != i32 {2147483647})
    {
        ++bad;
    }
    if (!throws([&] { static_cast<void>(static_cast<i32>(too_big)); }))
    {
        ++bad;
    }
#elif SN_FORM == 7
    // doc/modules/ROOT/pages/signed_integers.adoc:175-179, as written
    const char* what {"signed_integers.adoc:179 static_cast<i32>(a) + b with a an i16"};
    auto a = i16{100};
    auto b = i32{200};

    // auto result = a + b;  // Compile error: mismatched types
    auto result = static_cast<i32>(a) + b;  // OK: explicit promotion
    if (result != i32 {300})
    {
        ++bad;
    }
#elif SN_FORM == 8
    // doc/modules/ROOT/pages/signed_integers.adoc:160-165, as written
    const char* what {"signed_integers.adoc:163 static_cast<i32>(static_cast<u32>(s) & u32{0xFF}) with s an i32"};
    auto s = i32{0x1234};

    // auto m = s & i32{0xFF};                       // Compile error: bitwise ops disabled for signed
    auto m = static_cast<i32>(                       // OK: convert, mask, convert back
        static_cast<u32>(s) & u32{0xFF}
    );
    if (m != i32 {0x34})
    {
        ++bad;
    }
#else
#error "SN_FORM must be 1..8"
#endif
    if (bad != 0)
    {
        std::printf("VIOLATION: %s compiles but returns a wrong value or does not report an unrepresentable value\n", what);
    }
    return bad;
}

#endif // SN_FORM

} // namespace

int main()
{
    auto bad {control()};
#ifdef SN_FORM
    bad += probe();
#endif
    return bad == 0 ? 0 : 1;
}
