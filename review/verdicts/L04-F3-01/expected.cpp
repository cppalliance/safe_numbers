// L04-F3-01 validator: exact results with cpp_int only (no library header, no Boost.Int128).
// gcd and lcm are computed here with a plain Euclid loop on cpp_int, on absolute values.

#include <boost/multiprecision/cpp_int.hpp>
#include <iostream>

using boost::multiprecision::cpp_int;

static auto exact_gcd(cpp_int a, cpp_int b) -> cpp_int
{
    if (a < 0)
    {
        a = -a;
    }
    if (b < 0)
    {
        b = -b;
    }
    while (b != 0)
    {
        const cpp_int t {a % b};
        a = b;
        b = t;
    }
    return a;
}

static auto exact_lcm(cpp_int a, cpp_int b) -> cpp_int
{
    if (a == 0 || b == 0)
    {
        return cpp_int {0};
    }
    if (a < 0)
    {
        a = -a;
    }
    if (b < 0)
    {
        b = -b;
    }
    return a / exact_gcd(a, b) * b;
}

static void row(const char* call, const cpp_int& r, const cpp_int& lo, const cpp_int& hi)
{
    std::cout << call << " = " << r << (r >= lo && r <= hi ? "  fits" : "  DOES NOT FIT") << "\n";
}

int main()
{
    const cpp_int one {1};
    const cpp_int i8_min {-(one << 7)};
    const cpp_int i8_max {(one << 7) - 1};
    const cpp_int i16_min {-(one << 15)};
    const cpp_int i16_max {(one << 15) - 1};
    const cpp_int i32_min {-(one << 31)};
    const cpp_int i32_max {(one << 31) - 1};
    const cpp_int i64_min {-(one << 63)};
    const cpp_int i64_max {(one << 63) - 1};
    const cpp_int i128_min {-(one << 127)};
    const cpp_int i128_max {(one << 127) - 1};
    const cpp_int u8_max {(one << 8) - 1};
    const cpp_int u32_max {(one << 32) - 1};
    const cpp_int u128_max {(one << 128) - 1};

    row("gcd(i32 MIN, 6)", exact_gcd(i32_min, 6), i32_min, i32_max);
    row("gcd(6, i32 MIN)", exact_gcd(6, i32_min), i32_min, i32_max);
    row("gcd(i64 MIN, 6)", exact_gcd(i64_min, 6), i64_min, i64_max);
    row("gcd(-10, i64 MIN)", exact_gcd(-10, i64_min), i64_min, i64_max);
    row("gcd(i8 -128, 6)", exact_gcd(i8_min, 6), i8_min, i8_max);
    row("gcd(i16 -32768, 6)", exact_gcd(i16_min, 6), i16_min, i16_max);
    row("lcm(i32 MIN, 0)", exact_lcm(i32_min, 0), i32_min, i32_max);
    row("lcm(0, i64 MIN)", exact_lcm(0, i64_min), i64_min, i64_max);
    row("lcm(u32 65536, 65537)", exact_lcm(65536, 65537), 0, u32_max);
    row("lcm(u8 16, 17)", exact_lcm(16, 17), 0, u8_max);
    row("lcm(i32 46341, 46342)", exact_lcm(46341, 46342), i32_min, i32_max);
    row("gcd(i32 MIN, 0)", exact_gcd(i32_min, 0), i32_min, i32_max);
    row("lcm(u128 2^64, 2^64+1)", exact_lcm(one << 64, (one << 64) + 1), 0, u128_max);
    row("gcd(i128 MIN, 0)", exact_gcd(i128_min, 0), i128_min, i128_max);
    row("gcd(i32 MIN+1, 6)", exact_gcd(i32_min + 1, 6), i32_min, i32_max);

    // What a wrapped (mod 2^N) result would be, to explain the observed values
    std::cout << "lcm(65536, 65537) mod 2^32 = " << (exact_lcm(65536, 65537) % (one << 32)) << "\n";
    std::cout << "lcm(16, 17) mod 2^8 = " << (exact_lcm(16, 17) % (one << 8)) << "\n";
    std::cout << "lcm(46341, 46342) - 2^32 = " << (exact_lcm(46341, 46342) - (one << 32)) << "\n";
    return 0;
}
