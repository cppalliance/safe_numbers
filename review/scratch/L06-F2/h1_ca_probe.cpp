// H1 probe: which basis ops fail to build under gcc-ca when only the bounded domain decides the outcome
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

template <typename B, typename V>
auto make(V v) -> B
{
    return B {sn::opaque(v)};
}

template <typename F>
int run(const char* name, F f)
{
    try
    {
        f();
        std::printf("%s: no throw\n", name);
    }
    catch (const std::exception& e)
    {
        std::printf("%s: threw %s\n", name, e.what());
    }
    return 0;
}

int main()
{
#if CASE == 1   // shl, count domain [40, 50]
    const auto c {make<bounded_uint<40U, 50U>>(static_cast<std::uint8_t>(45))};
    const u32 x {sn::opaque(std::uint32_t{1})};
    run("shl", [&] { return x << static_cast<u32>(c); });
#elif CASE == 2 // shr, count domain [40, 50]
    const auto c {make<bounded_uint<40U, 50U>>(static_cast<std::uint8_t>(45))};
    const u32 x {sn::opaque(std::uint32_t{1})};
    run("shr", [&] { return x >> static_cast<u32>(c); });
#elif CASE == 3 // shl, value domain has the top bit set, any count
    const auto v {make<bounded_uint<0x80000000U, 0xFFFFFFFFU>>(std::uint32_t{0x80000001U})};
    const u32 c {sn::opaque(std::uint32_t{0})};
    run("shl_topbit", [&] { return static_cast<u32>(v) << c; });
#elif CASE == 4 // sub u32, always underflows
    const auto a {make<bounded_uint<0U, 10U>>(static_cast<std::uint8_t>(5))};
    const auto b {make<bounded_uint<20U, 30U>>(static_cast<std::uint8_t>(25))};
    run("sub_u32", [&] { return static_cast<u32>(a) - static_cast<u32>(b); });
#elif CASE == 5 // mul u32, always overflows
    const auto a {make<bounded_uint<70000U, 80000U>>(std::uint32_t{70001})};
    run("mul_u32", [&] { return static_cast<u32>(a) * static_cast<u32>(a); });
#elif CASE == 6 // sub u64
    const auto a {make<bounded_uint<0U, 10U>>(static_cast<std::uint8_t>(5))};
    const auto b {make<bounded_uint<20U, 30U>>(static_cast<std::uint8_t>(25))};
    run("sub_u64", [&] { return static_cast<u64>(a) - static_cast<u64>(b); });
#elif CASE == 7 // signed sub i32, always overflows
    const auto a {make<bounded_int<2000000000, 2100000000>>(std::int32_t{2000000001})};
    const auto b {make<bounded_int<-2100000000, -2000000000>>(std::int32_t{-2000000001})};
    run("sub_i32", [&] { return static_cast<i32>(a) - static_cast<i32>(b); });
#elif CASE == 8 // signed mul i32
    const auto a {make<bounded_int<70000, 80000>>(std::int32_t{70001})};
    run("mul_i32", [&] { return static_cast<i32>(a) * static_cast<i32>(a); });
#elif CASE == 9 // signed add i32
    const auto a {make<bounded_int<2000000000, 2100000000>>(std::int32_t{2000000001})};
    run("add_i32", [&] { return static_cast<i32>(a) + static_cast<i32>(a); });
#elif CASE == 10 // unsigned add u32 (guard names the operands)
    const auto a {make<bounded_uint<4000000000U, 4100000000U>>(std::uint32_t{4000000001U})};
    run("add_u32", [&] { return static_cast<u32>(a) + static_cast<u32>(a); });
#elif CASE == 11 // div: divisor domain cannot be all zero; quotient of domain [0,3] by 4 is always 0
    const auto a {make<bounded_uint<0U, 3U>>(static_cast<std::uint8_t>(2))};
    const u32 x {sn::opaque(std::uint32_t{100})};
    run("div_zero", [&] { return x / (static_cast<u32>(a) / u32{4U}); });
#elif CASE == 12 // signed MIN / -1: lhs domain {MIN, MIN+1}? not provable; rhs domain [-1,-1] impossible. skip: mod by domain
    const auto a {make<bounded_int<-2, -1>>(static_cast<std::int8_t>(-1))};
    const i32 x {sn::opaque(std::int32_t{5})};
    run("ctl_div", [&] { return x / static_cast<i32>(a); });
#elif CASE == 13 // u8 sub
    const auto a {make<bounded_uint<0U, 10U>>(static_cast<std::uint8_t>(5))};
    const auto b {make<bounded_uint<20U, 30U>>(static_cast<std::uint8_t>(25))};
    run("sub_u8", [&] { return static_cast<u8>(a) - static_cast<u8>(b); });
#elif CASE == 14 // u16 shl by count domain [16,20]
    const auto c {make<bounded_uint<16U, 20U>>(static_cast<std::uint8_t>(17))};
    const u16 x {sn::opaque(std::uint16_t{1})};
    run("shl_u16", [&] { return x << static_cast<u16>(c); });
#elif CASE == 15 // u64 shl by count domain [64,100]
    const auto c {make<bounded_uint<64U, 100U>>(static_cast<std::uint8_t>(70))};
    const u64 x {sn::opaque(std::uint64_t{1})};
    run("shl_u64", [&] { return x << static_cast<u64>(c); });
#elif CASE == 16 // u8 shr by count domain [8,9]
    const auto c {make<bounded_uint<8U, 9U>>(static_cast<std::uint8_t>(8))};
    const u8 x {sn::opaque(std::uint8_t{1})};
    run("shr_u8", [&] { return x >> static_cast<u8>(c); });
#elif CASE == 17 // u128 shl by count domain [128,200]
    const auto c {make<bounded_uint<128U, 200U>>(static_cast<std::uint8_t>(130))};
    const u128 x {sn::opaque(std::uint64_t{1})};
    run("shl_u128", [&] { return x << static_cast<u128>(c); });
#endif
    return 0;
}
