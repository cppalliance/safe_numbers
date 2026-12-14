// Probe for D-23 from the constant-evaluation side: is an lcm or gcd whose result is not
// representable a constant expression, and what does the runtime call return?
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include "oracle/constexpr_probe.hpp"
#include <cstdio>
#include <cstdint>
#include <limits>

using namespace boost::safe_numbers;

#define ROW(name, ce, expr) std::printf("%-44s constant %d runtime %lld\n", name, static_cast<int>(ce), static_cast<long long>(expr))

int main()
{
    // lcm, result 2^32 + 65536 does not fit u32
    ROW("lcm(u32 65536, u32 65537)", SN_IS_CONSTANT(lcm(u32 {65536U}, u32 {65537U})),
        static_cast<std::uint32_t>(lcm(u32 {sn::opaque<std::uint32_t>(65536U)}, u32 {sn::opaque<std::uint32_t>(65537U)})));
    ROW("lcm(i32 65536, i32 65537)", SN_IS_CONSTANT(lcm(i32 {65536}, i32 {65537})),
        static_cast<std::int32_t>(lcm(i32 {sn::opaque<std::int32_t>(65536)}, i32 {sn::opaque<std::int32_t>(65537)})));
    ROW("lcm(i32 46341, i32 46342)", SN_IS_CONSTANT(lcm(i32 {46341}, i32 {46342})),
        static_cast<std::int32_t>(lcm(i32 {sn::opaque<std::int32_t>(46341)}, i32 {sn::opaque<std::int32_t>(46342)})));
    ROW("lcm(u8 16, u8 17)", SN_IS_CONSTANT(lcm(u8 {16U}, u8 {17U})),
        static_cast<std::uint8_t>(lcm(u8 {sn::opaque<std::uint8_t>(16U)}, u8 {sn::opaque<std::uint8_t>(17U)})));
    ROW("lcm(i8 64, i8 3)", SN_IS_CONSTANT(lcm(i8 {64}, i8 {3})),
        static_cast<std::int8_t>(lcm(i8 {sn::opaque<std::int8_t>(64)}, i8 {sn::opaque<std::int8_t>(3)})));
    ROW("lcm(u64 2^32, u64 2^32+1)", SN_IS_CONSTANT(lcm(u64 {4294967296ULL}, u64 {4294967297ULL})),
        static_cast<std::uint64_t>(lcm(u64 {sn::opaque<std::uint64_t>(4294967296ULL)}, u64 {sn::opaque<std::uint64_t>(4294967297ULL)})));
    ROW("lcm(i64 2^32, i64 2^32+1)", SN_IS_CONSTANT(lcm(i64 {4294967296LL}, i64 {4294967297LL})),
        static_cast<std::int64_t>(lcm(i64 {sn::opaque<std::int64_t>(4294967296LL)}, i64 {sn::opaque<std::int64_t>(4294967297LL)})));
    ROW("lcm(i32 MIN, i32 1)", SN_IS_CONSTANT(lcm(i32 {std::numeric_limits<std::int32_t>::min()}, i32 {1})),
        static_cast<std::int32_t>(lcm(i32 {sn::opaque(std::numeric_limits<std::int32_t>::min())}, i32 {sn::opaque<std::int32_t>(1)})));
    // gcd, result 2^31 does not fit i32
    ROW("gcd(i32 MIN, i32 0)", SN_IS_CONSTANT(gcd(i32 {std::numeric_limits<std::int32_t>::min()}, i32 {0})),
        static_cast<std::int32_t>(gcd(i32 {sn::opaque(std::numeric_limits<std::int32_t>::min())}, i32 {sn::opaque<std::int32_t>(0)})));
    ROW("gcd(i8 MIN, i8 MIN)", SN_IS_CONSTANT(gcd(i8 {std::numeric_limits<std::int8_t>::min()}, i8 {std::numeric_limits<std::int8_t>::min()})),
        static_cast<std::int8_t>(gcd(i8 {sn::opaque(std::numeric_limits<std::int8_t>::min())}, i8 {sn::opaque(std::numeric_limits<std::int8_t>::min())})));
    ROW("gcd(i64 MIN, i64 0)", SN_IS_CONSTANT(gcd(i64 {std::numeric_limits<std::int64_t>::min()}, i64 {0})),
        static_cast<std::int64_t>(gcd(i64 {sn::opaque(std::numeric_limits<std::int64_t>::min())}, i64 {sn::opaque<std::int64_t>(0)})));
    // controls
    ROW("control lcm(u32 4, u32 6)", SN_IS_CONSTANT(lcm(u32 {4U}, u32 {6U})),
        static_cast<std::uint32_t>(lcm(u32 {sn::opaque<std::uint32_t>(4U)}, u32 {sn::opaque<std::uint32_t>(6U)})));
    ROW("control gcd(i32 -12, i32 18)", SN_IS_CONSTANT(gcd(i32 {-12}, i32 {18})),
        static_cast<std::int32_t>(gcd(i32 {sn::opaque<std::int32_t>(-12)}, i32 {sn::opaque<std::int32_t>(18)})));
    return 0;
}
