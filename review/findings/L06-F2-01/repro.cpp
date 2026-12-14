// L06-F2-01: with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, a shift whose operands are runtime
// values is a build error when the domain of a bounded type proves that the shift fails.
//
// SN_CASE selects one operation. Every operand is a runtime value (sn::opaque). No operand is
// a compile-time constant, so by C.CA.EXEMPT.1 no case may be diagnosed at build time. In cases
// 1 to 8 the operation must build and throw std::overflow_error (or std::underflow_error) at
// runtime. In case 9 the shift is never executed and the program must build and return 7.
//
//   1  x << count, count from bounded_uint<40U, 50U>            (u32)
//   2  x >> count, count from bounded_uint<40U, 50U>            (u32)
//   3  value << count, value from bounded_uint<2^31, 2^32 - 1>  (u32, any runtime count)
//   4  a + a, a from bounded_uint<4000000000U, 4100000000U>     (u32, control: same shape)
//   5  a - b, a from bounded_uint<0U, 10U>, b from <20U, 30U>   (u32, control: same shape)
//   6  a * a, a from bounded_uint<70000U, 80000U>               (u32, control: same shape)
//   7  a + a, a from bounded_int<2000000000, 2100000000>        (i32, control: same shape)
//   8  a - b, a as in 7, b from bounded_int<-2100000000, -2000000000>  (i32, control: same shape)
//   9  do_shift ? x << count : x, count from bounded_uint<40U, 50U>, do_shift false at runtime

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#ifndef SN_CASE
#  define SN_CASE 1
#endif

// Runs f, which must throw E. Returns 0 when it does.
template <typename E, typename F>
auto must_throw(const char* const what, F f) -> int
{
    try
    {
        const auto r {f()};
        static_cast<void>(r);
        std::printf("VIOLATION: %s returned a value instead of throwing\n", what);
        return 1;
    }
    catch (const E&)
    {
        return 0;
    }
    catch (const std::exception& e)
    {
        std::printf("VIOLATION: %s threw another exception: %s\n", what, e.what());
        return 1;
    }
}

#if SN_CASE == 9
// Returns x unless do_shift is set. The caller below never sets it.
[[gnu::noinline]] auto scale(const u32 x, const bounded_uint<40U, 50U> count, const bool do_shift) -> u32
{
    return do_shift ? x << static_cast<u32>(count) : x;
}
#endif

auto main() -> int
{
#if SN_CASE == 1
    const bounded_uint<40U, 50U> count {sn::opaque(static_cast<std::uint8_t>(45))};
    const u32 x {sn::opaque(std::uint32_t{1})};
    return must_throw<std::overflow_error>("u32 << count in [40, 50]", [&] { return x << static_cast<u32>(count); });
#elif SN_CASE == 2
    const bounded_uint<40U, 50U> count {sn::opaque(static_cast<std::uint8_t>(45))};
    const u32 x {sn::opaque(std::uint32_t{1})};
    return must_throw<std::overflow_error>("u32 >> count in [40, 50]", [&] { return x >> static_cast<u32>(count); });
#elif SN_CASE == 3
    const bounded_uint<0x80000000U, 0xFFFFFFFFU> value {sn::opaque(std::uint32_t{0x80000001U})};
    const u32 count {sn::opaque(std::uint32_t{0})};
    return must_throw<std::overflow_error>("value in [2^31, 2^32 - 1] << count", [&] { return static_cast<u32>(value) << count; });
#elif SN_CASE == 4
    const bounded_uint<4000000000U, 4100000000U> a {sn::opaque(std::uint32_t{4000000001U})};
    return must_throw<std::overflow_error>("a + a, a in [4000000000, 4100000000]", [&] { return static_cast<u32>(a) + static_cast<u32>(a); });
#elif SN_CASE == 5
    const bounded_uint<0U, 10U> a {sn::opaque(static_cast<std::uint8_t>(5))};
    const bounded_uint<20U, 30U> b {sn::opaque(static_cast<std::uint8_t>(25))};
    return must_throw<std::underflow_error>("a - b, a in [0, 10], b in [20, 30]", [&] { return static_cast<u32>(a) - static_cast<u32>(b); });
#elif SN_CASE == 6
    const bounded_uint<70000U, 80000U> a {sn::opaque(std::uint32_t{70001})};
    return must_throw<std::overflow_error>("a * a, a in [70000, 80000]", [&] { return static_cast<u32>(a) * static_cast<u32>(a); });
#elif SN_CASE == 7
    const bounded_int<2000000000, 2100000000> a {sn::opaque(std::int32_t{2000000001})};
    return must_throw<std::overflow_error>("a + a, a in [2000000000, 2100000000] (i32)", [&] { return static_cast<i32>(a) + static_cast<i32>(a); });
#elif SN_CASE == 8
    const bounded_int<2000000000, 2100000000> a {sn::opaque(std::int32_t{2000000001})};
    const bounded_int<-2100000000, -2000000000> b {sn::opaque(std::int32_t{-2000000001})};
    return must_throw<std::overflow_error>("a - b, a in [2000000000, 2100000000], b in [-2100000000, -2000000000] (i32)", [&] { return static_cast<i32>(a) - static_cast<i32>(b); });
#elif SN_CASE == 9
    const bounded_uint<40U, 50U> count {sn::opaque(static_cast<std::uint8_t>(45))};
    const auto r {scale(u32 {sn::opaque(std::uint32_t{7})}, count, sn::opaque(false))};
    if (r != u32 {7U})
    {
        std::printf("VIOLATION: scale(7, count, false) returned %u instead of 7\n",
                    static_cast<unsigned>(static_cast<std::uint32_t>(r)));
        return 1;
    }
    return 0;
#else
#  error "SN_CASE must be 1 to 9"
#endif
}
