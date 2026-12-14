// Validator side checks for L04-F3-01 (not the minimized reproducer)
#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;

template <auto F>
concept constant_evaluable = requires { typename std::integral_constant<int, ((void)F(), 0)>; };
#define IS_CONST(...) (constant_evaluable<[] { return (__VA_ARGS__); }>)

// Operands visible to the optimizer, not a constant-evaluated context
[[gnu::noinline]] int folded_gcd()
{
    const i32 a {std::numeric_limits<std::int32_t>::min()};
    const i32 b {6};
    return static_cast<std::int32_t>(gcd(a, b));
}

// Does the optimizer use the negation to assume x != MIN?
[[gnu::noinline]] int after_gcd_is_min(const std::int32_t x)
{
    const auto g {gcd(i32 {x}, i32 {6})};
    (void)g;
    return x == std::numeric_limits<std::int32_t>::min() ? 1 : 0;
}

int main()
{
    std::printf("CE gcd(i8{-128}, i8{6}): %d\n", static_cast<int>(IS_CONST(gcd(i8 {std::int8_t {-128}}, i8 {std::int8_t {6}}))));
    std::printf("CE gcd(i16{-32768}, i16{6}): %d\n", static_cast<int>(IS_CONST(gcd(i16 {std::int16_t {-32768}}, i16 {std::int16_t {6}}))));
    std::printf("CE gcd(i32{MIN}, i32{6}): %d\n", static_cast<int>(IS_CONST(gcd(i32 {std::numeric_limits<std::int32_t>::min()}, i32 {6}))));
    std::printf("CE gcd(i32{MIN+1}, i32{6}): %d\n", static_cast<int>(IS_CONST(gcd(i32 {std::numeric_limits<std::int32_t>::min() + 1}, i32 {6}))));
    std::printf("CE gcd(i128{MIN}, i128{6}): %d\n", static_cast<int>(IS_CONST(gcd(i128 {std::numeric_limits<boost::int128::int128>::min()}, i128 {boost::int128::int128 {6}}))));
    std::printf("CE lcm(i32{MIN}, i32{0}): %d\n", static_cast<int>(IS_CONST(lcm(i32 {std::numeric_limits<std::int32_t>::min()}, i32 {0}))));
    std::printf("CE lcm(u32{65536}, u32{65537}): %d\n", static_cast<int>(IS_CONST(lcm(u32 {65536U}, u32 {65537U}))));
    std::printf("CE lcm(u8{16}, u8{17}): %d\n", static_cast<int>(IS_CONST(lcm(u8 {std::uint8_t {16}}, u8 {std::uint8_t {17}}))));
    std::printf("CE lcm(i32{46341}, i32{46342}): %d\n", static_cast<int>(IS_CONST(lcm(i32 {46341}, i32 {46342}))));
    std::printf("CE gcd(i32{MIN}, i32{0}): %d\n", static_cast<int>(IS_CONST(gcd(i32 {std::numeric_limits<std::int32_t>::min()}, i32 {0}))));
    std::printf("CE gcd(i8{-128}, i8{0}): %d\n", static_cast<int>(IS_CONST(gcd(i8 {std::int8_t {-128}}, i8 {std::int8_t {0}}))));
#if defined(CLANG_SILENT_CE)
    constexpr auto l {lcm(u32 {65536U}, u32 {65537U})};
    std::printf("constexpr lcm(u32{65536}, u32{65537}) == %u\n", static_cast<unsigned>(static_cast<std::uint32_t>(l)));
    constexpr auto l8 {lcm(u8 {std::uint8_t {16}}, u8 {std::uint8_t {17}})};
    std::printf("constexpr lcm(u8{16}, u8{17}) == %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(l8)));
    constexpr auto g8 {gcd(i8 {std::int8_t {-128}}, i8 {std::int8_t {0}})};
    std::printf("constexpr gcd(i8{-128}, i8{0}) == %d\n", static_cast<int>(static_cast<std::int8_t>(g8)));
#endif
    std::printf("folded gcd(i32{MIN}, i32{6}) = %d (exact 2)\n", folded_gcd());
    volatile std::int32_t vm {std::numeric_limits<std::int32_t>::min()};
    std::printf("after gcd(x, 6) with x == MIN: x == MIN is %d (must be 1)\n", after_gcd_is_min(vm));
    return 0;
}
