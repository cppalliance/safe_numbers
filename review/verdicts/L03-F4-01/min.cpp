// L03-F4-01 minimized: direct static_cast between two different safe integer types.
// No MIN_FORM: one TU that always builds. It asks, per required conversion, whether
// static_cast<To>(From) is well-formed, and returns 1 when a required one is not.
// -DMIN_FORM=1..8: the conversion written out. The build must succeed (C.CONV.SAFE2SAFE.1).

#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <cstdio>
#include <exception>

using namespace boost::safe_numbers;

template <typename To, typename From>
concept direct_cast = requires(const From& x) { static_cast<To>(x); };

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

#ifndef MIN_FORM

int report(const char* what, const bool well_formed)
{
    if (!well_formed)
    {
        std::printf("VIOLATION: %s is not well-formed\n", what);
        return 1;
    }
    return 0;
}

int main()
{
    // Control: the probe sees the conversions that do exist, and they give the right values.
    static_assert(direct_cast<std::uint64_t, u8>);
    static_assert(direct_cast<std::int32_t, i16>);
    static_assert(direct_cast<u64, std::uint64_t>);
    volatile std::uint8_t raw {200};
    const u8 small {raw};
    const u64 wide {static_cast<std::uint64_t>(small)};
    if (static_cast<std::uint64_t>(wide) != 200U)
    {
        std::printf("control failed\n");
        return 2;
    }

    auto bad {0};
    bad += report("(a) static_cast<u64>(u8)", direct_cast<u64, u8>);
    bad += report("(a) static_cast<i32>(i16)", direct_cast<i32, i16>);
    bad += report("(b) static_cast<u8>(u16)", direct_cast<u8, u16>);
    bad += report("(b) static_cast<i8>(i64)", direct_cast<i8, i64>);
    bad += report("(c) static_cast<u32>(i32)", direct_cast<u32, i32>);
    bad += report("(c) static_cast<i32>(u32)", direct_cast<i32, u32>);
    return bad == 0 ? 0 : 1;
}

#else

int main()
{
    auto bad {0};
#if MIN_FORM == 1
    volatile std::uint8_t raw {200};
    const u8 a {raw};
    bad += static_cast<std::uint64_t>(static_cast<u64>(a)) != 200U;
#elif MIN_FORM == 2
    volatile std::int16_t raw {-100};
    const i16 a {raw};
    bad += static_cast<std::int32_t>(static_cast<i32>(a)) != -100;
#elif MIN_FORM == 3
    volatile std::uint16_t raw_fits {255};
    volatile std::uint16_t raw_big {256};
    const u16 fits {raw_fits};
    const u16 big {raw_big};
    bad += static_cast<std::uint8_t>(static_cast<u8>(fits)) != 255U;
    bad += !throws([&] { static_cast<void>(static_cast<u8>(big)); });
#elif MIN_FORM == 4
    volatile std::int64_t raw_fits {-128};
    volatile std::int64_t raw_low {-129};
    volatile std::int64_t raw_high {128};
    const i64 fits {raw_fits};
    const i64 low {raw_low};
    const i64 high {raw_high};
    bad += static_cast<std::int8_t>(static_cast<i8>(fits)) != -128;
    bad += !throws([&] { static_cast<void>(static_cast<i8>(low)); });
    bad += !throws([&] { static_cast<void>(static_cast<i8>(high)); });
#elif MIN_FORM == 5
    volatile std::int32_t raw_fits {2147483647};
    volatile std::int32_t raw_neg {-1};
    const i32 fits {raw_fits};
    const i32 neg {raw_neg};
    bad += static_cast<std::uint32_t>(static_cast<u32>(fits)) != 2147483647U;
    bad += !throws([&] { static_cast<void>(static_cast<u32>(neg)); });
#elif MIN_FORM == 6
    volatile std::uint32_t raw_fits {2147483647U};
    volatile std::uint32_t raw_big {2147483648U};
    const u32 fits {raw_fits};
    const u32 big {raw_big};
    bad += static_cast<std::int32_t>(static_cast<i32>(fits)) != 2147483647;
    bad += !throws([&] { static_cast<void>(static_cast<i32>(big)); });
#elif MIN_FORM == 7
    // doc/modules/ROOT/pages/signed_integers.adoc:175-179, verbatim
    auto a = i16{100};
    auto b = i32{200};

    // auto result = a + b;  // Compile error: mismatched types
    auto result = static_cast<i32>(a) + b;  // OK: explicit promotion
    bad += static_cast<std::int32_t>(result) != 300;
#elif MIN_FORM == 8
    // doc/modules/ROOT/pages/signed_integers.adoc:160-165, verbatim
    auto s = i32{0x1234};

    // auto m = s & i32{0xFF};                       // Compile error: bitwise ops disabled for signed
    auto m = static_cast<i32>(                       // OK: convert, mask, convert back
        static_cast<u32>(s) & u32{0xFF}
    );
    bad += static_cast<std::int32_t>(m) != 0x34;
#else
#error "MIN_FORM must be 1..8"
#endif
    if (bad != 0)
    {
        std::printf("VIOLATION: form %d builds but gives a wrong value or misses an error\n", MIN_FORM);
        return 1;
    }
    return 0;
}

#endif
