// H1 (continued): floats, bounded types, conversions, literals, cmath, byte conversions.
#include "ce26.hpp"
#include <span>
#include <cstddef>

using namespace boost::safe_numbers::literals;

template <typename F, typename B>
void run_float(const char* tname)
{
    constexpr B qnan {std::numeric_limits<B>::quiet_NaN()};
    constexpr B snan {std::numeric_limits<B>::signaling_NaN()};
    constexpr B inf {std::numeric_limits<B>::infinity()};
    constexpr B mx {std::numeric_limits<B>::max()};
    constexpr B one {1};
    constexpr B zero {0};

    CASE2("qnan + 1", OP2(x + y), F {qnan}, F {one});
    CASE2("1 + qnan", OP2(x + y), F {one}, F {qnan});
    CASE2("snan + 1", OP2(x + y), F {snan}, F {one});
    CASE2("inf + 1", OP2(x + y), F {inf}, F {one});
    CASE2("-inf + 1", OP2(x + y), F {-inf}, F {one});
    CASE2("inf + -inf", OP2(x + y), F {inf}, F {-inf});
    CASE2("max + max", OP2(x + y), F {mx}, F {mx});
    CASE2("-max + -max", OP2(x + y), F {-mx}, F {-mx});

    CASE2("qnan - 1", OP2(x - y), F {qnan}, F {one});
    CASE2("snan - 1", OP2(x - y), F {snan}, F {one});
    CASE2("inf - 1", OP2(x - y), F {inf}, F {one});
    CASE2("-inf - 1", OP2(x - y), F {-inf}, F {one});
    CASE2("inf - inf", OP2(x - y), F {inf}, F {inf});
    CASE2("max - -max", OP2(x - y), F {mx}, F {-mx});
    CASE2("-max - max", OP2(x - y), F {-mx}, F {mx});

    CASE2("qnan * 1", OP2(x * y), F {qnan}, F {one});
    CASE2("snan * 1", OP2(x * y), F {snan}, F {one});
    CASE2("inf * 1", OP2(x * y), F {inf}, F {one});
    CASE2("-inf * 1", OP2(x * y), F {-inf}, F {one});
    CASE2("inf * 0", OP2(x * y), F {inf}, F {zero});
    CASE2("max * max", OP2(x * y), F {mx}, F {mx});
    CASE2("max * -max", OP2(x * y), F {mx}, F {-mx});

    CASE2("qnan / 1", OP2(x / y), F {qnan}, F {one});
    CASE2("snan / 1", OP2(x / y), F {snan}, F {one});
    CASE2("inf / 1", OP2(x / y), F {inf}, F {one});
    CASE2("-inf / 1", OP2(x / y), F {-inf}, F {one});
    CASE2("inf / inf", OP2(x / y), F {inf}, F {inf});
    CASE2("1 / 0", OP2(x / y), F {one}, F {zero});
    CASE2("-1 / 0", OP2(x / y), F {-one}, F {zero});
    CASE2("0 / 0", OP2(x / y), F {zero}, F {zero});
    CASE2("1 / inf (no error?)", OP2(x / y), F {one}, F {inf});
    CASE2("max / min_denorm", OP2(x / y), F {mx}, F {std::numeric_limits<B>::denorm_min()});

}

template <typename F, typename B>
void run_cmath(const char* tname)
{
    constexpr B inf {std::numeric_limits<B>::infinity()};
    constexpr B mx {std::numeric_limits<B>::max()};
    constexpr B qnan {std::numeric_limits<B>::quiet_NaN()};
    CASE1("sqrt(-1)", OP1(sqrt(x)), F {B {-1}});
    CASE1("sqrt(qnan)", OP1(sqrt(x)), F {qnan});
    CASE1("sqrt(inf)", OP1(sqrt(x)), F {inf});
    CASE1("exp(max)", OP1(exp(x)), F {mx});
    CASE1("exp(inf)", OP1(exp(x)), F {inf});
    CASE1("log(0)", OP1(log(x)), F {B {0}});
    CASE1("log(-1)", OP1(log(x)), F {B {-1}});
    CASE1("fabs(inf)", OP1(fabs(x)), F {inf});
    CASE1("fabs(-inf)", OP1(fabs(x)), F {-inf});
    CASE1("abs(-inf)", OP1(abs(x)), F {-inf});
    CASE1("fabs(qnan)", OP1(fabs(x)), F {qnan});
    CASE1("floor(inf)", OP1(floor(x)), F {inf});
    CASE1("floor(-inf)", OP1(floor(x)), F {-inf});
    CASE1("ceil(qnan)", OP1(ceil(x)), F {qnan});
    CASE1("trunc(-inf)", OP1(trunc(x)), F {-inf});
    CASE1("round(inf)", OP1(round(x)), F {inf});
    CASE2("copysign(inf, -1)", OP2(copysign(x, y)), F {inf}, F {B {-1}});
    CASE2("copysign(inf, 1)", OP2(copysign(x, y)), F {inf}, F {B {1}});
    CASE2("fmax(inf, 3)", OP2(fmax(x, y)), F {inf}, F {B {3}});
    CASE2("fmin(-inf, 3)", OP2(fmin(x, y)), F {-inf}, F {B {3}});
    CASE2("fmax(qnan, qnan)", OP2(fmax(x, y)), F {qnan}, F {qnan});
    CASE2("fmod(1, 0)", OP2(fmod(x, y)), F {B {1}}, F {B {0}});
    CASE2("pow(max, 2)", OP2(pow(x, y)), F {mx}, F {B {2}});
    CASE2("pow(0, -1)", OP2(pow(x, y)), F {B {0}}, F {B {-1}});
    CASE2("hypot(max, max)", OP2(hypot(x, y)), F {mx}, F {mx});
    CASE2("fdim(inf, 0)", OP2(fdim(x, y)), F {inf}, F {B {0}});
    CASE2("nextafter(max, inf)", OP2(nextafter(x, y)), F {mx}, F {inf});
    CASE2("atan2(qnan, 1)", OP2(atan2(x, y)), F {qnan}, F {B {1}});
    CASE1("tgamma(0)", OP1(tgamma(x)), F {B {0}});
    CASE1("lgamma(0)", OP1(lgamma(x)), F {B {0}});
    CASE1("cosh(max)", OP1(cosh(x)), F {mx});
    CASE1("sinh(-max)", OP1(sinh(x)), F {-mx});
    CASE1("acos(2)", OP1(acos(x)), F {B {2}});
    CASE1("asin(2)", OP1(asin(x)), F {B {2}});
    CASE1("atanh(1)", OP1(atanh(x)), F {B {1}});
    CASE1("atanh(-1)", OP1(atanh(x)), F {B {-1}});
    CASE1("log1p(-1)", OP1(log1p(x)), F {B {-1}});
    CASE1("log2(0)", OP1(log2(x)), F {B {0}});
    CASE1("log10(0)", OP1(log10(x)), F {B {0}});
    CASE1("logb(0)", OP1(logb(x)), F {B {0}});
    CASE1("cbrt(inf)", OP1(cbrt(x)), F {inf});
    CASE1("exp2(max)", OP1(exp2(x)), F {mx});
    CASE1("expm1(max)", OP1(expm1(x)), F {mx});
}

void run_bounded()
{
    {
        const char* tname {"bu<0,100>"};
        using T = bounded_uint<0U, 100U>;
        CASE2("60 + 50 (domain)", OP2(x + y), T {60U}, T {50U});
        CASE2("10 - 20 (basis underflow)", OP2(x - y), T {10U}, T {20U});
        CASE2("20 * 20 (domain)", OP2(x * y), T {20U}, T {20U});
        CASE2("1 / 0", OP2(x / y), T {1U}, T {0U});
        CASE2("1 % 0", OP2(x % y), T {1U}, T {0U});
        CASE1("++ at Max", OP1(++x), T {100U});
        CASE1("-- at Min", OP1(--x), T {0U});
        CASE1("x++ at Max", OP1(x++), T {100U});
        CASE2("+= domain", OP2(x += y), T {60U}, T {50U});
        CASE1("ctor from basis out of range", OP1(T {x}), u8 {std::uint8_t {101}});
        CASE1("ctor from underlying out of range", OP1(T {x}), std::uint8_t {101});
    }
    {
        const char* tname {"bu<0,255>"};
        using T = bounded_uint<0U, 255U>;
        CASE2("200 + 100 (overflow)", OP2(x + y), T {200U}, T {100U});
        CASE2("20 * 20 (overflow)", OP2(x * y), T {20U}, T {20U});
        CASE1("++ at Max", OP1(++x), T {255U});
        CASE1("-- at Min", OP1(--x), T {0U});
    }
    {
        const char* tname {"bu<10,1000>"};
        using T = bounded_uint<10U, 1000U>;
        CASE2("15 - 10 (domain)", OP2(x - y), T {15U}, T {10U});
        CASE2("10 / 10 (domain)", OP2(x / y), T {10U}, T {10U});
        CASE2("20 % 10 (domain)", OP2(x % y), T {20U}, T {10U});
        CASE1("-- at Min", OP1(--x), T {10U});
        CASE1("narrow to u8 300", OP1(static_cast<u8>(x)), T {300U});
        CASE1("narrow to uint8_t 300", OP1(static_cast<std::uint8_t>(x)), T {300U});
        CASE1("to bounded<0,100> 300", OP1((static_cast<bounded_uint<0U, 100U>>(x))), T {300U});
    }
    {
        const char* tname {"bi<-100,100>"};
        using T = bounded_int<-100, 100>;
        CASE2("60 + 50 (domain)", OP2(x + y), T {60}, T {50});
        CASE2("-60 + -50 (domain)", OP2(x + y), T {-60}, T {-50});
        CASE2("-60 - 50 (domain)", OP2(x - y), T {-60}, T {50});
        CASE2("20 * 20 (domain)", OP2(x * y), T {20}, T {20});
        CASE2("100 + 100 (basis overflow)", OP2(x + y), T {100}, T {100});
        CASE2("-100 + -100 (basis underflow)", OP2(x + y), T {-100}, T {-100});
        CASE2("100 * 100 (basis overflow)", OP2(x * y), T {100}, T {100});
        CASE2("100 * -100 (basis underflow)", OP2(x * y), T {100}, T {-100});
        CASE2("1 / 0", OP2(x / y), T {1}, T {0});
        CASE2("1 % 0", OP2(x % y), T {1}, T {0});
        CASE1("++ at Max", OP1(++x), T {100});
        CASE1("-- at Min", OP1(--x), T {-100});
        CASE1("ctor out of range", OP1(T {x}), std::int8_t {101});
    }
    {
        const char* tname {"bi<-128,127>"};
        using T = bounded_int<-128, 127>;
        CASE2("MIN / -1", OP2(x / y), T {-128}, T {-1});
        CASE2("MIN % -1", OP2(x % y), T {-128}, T {-1});
        CASE1("-MIN", OP1(-x), T {-128});
        CASE1("++ at Max", OP1(++x), T {127});
        CASE1("-- at Min", OP1(--x), T {-128});
    }
    {
        const char* tname {"bi<-128,100>"};
        using T = bounded_int<-128, 100>;
        CASE1("-(-128) (basis)", OP1(-x), T {-128});
        CASE1("-(-110) (domain)", OP1(-x), T {-110});
        CASE2("-110 / -1 (domain)", OP2(x / y), T {-110}, T {-1});
    }
    {
        const char* tname {"bi<-1000,1000>"};
        using T = bounded_int<-1000, 1000>;
        CASE1("narrow to i8 300", OP1(static_cast<i8>(x)), T {300});
        CASE1("narrow to int8_t -300", OP1(static_cast<std::int8_t>(x)), T {-300});
        CASE1("to bounded<-100,100> 300", OP1((static_cast<bounded_int<-100, 100>>(x))), T {300});
    }
    {
        const char* tname {"bf<0.0,10.0>"};
        using T = bounded_float<0.0, 10.0>;
        constexpr double qnan {std::numeric_limits<double>::quiet_NaN()};
        CASE2("6 + 5 (domain)", OP2(x + y), T {6.0}, T {5.0});
        CASE2("1 - 2 (domain)", OP2(x - y), T {1.0}, T {2.0});
        CASE2("4 * 4 (domain)", OP2(x * y), T {4.0}, T {4.0});
        CASE2("1 / 0", OP2(x / y), T {1.0}, T {0.0});
        CASE2("0 / 0", OP2(x / y), T {0.0}, T {0.0});
        CASE2("10 / 0.5 (domain)", OP2(x / y), T {10.0}, T {0.5});
        CASE2("+= domain", OP2(x += y), T {6.0}, T {5.0});
        CASE1("ctor 11.0", OP1(T {x}), 11.0);
        CASE1("ctor -1.0", OP1(T {x}), -1.0);
        CASE1("ctor qnan", OP1(T {x}), qnan);
        CASE1("ctor f64 11.0", OP1(T {x}), f64 {11.0});
        CASE1("ctor f64 qnan", OP1(T {x}), f64 {qnan});
    }
    {
        const char* tname {"bf<0.0,1e300>"};
        using T = bounded_float<0.0, 1e300>;
        CASE1("narrow to float 1e300", OP1(static_cast<float>(x)), T {1e300});
        CASE2("1e300 * 1e300 (overflow)", OP2(x * y), T {1e300}, T {1e300});
        CASE1("to bounded<0.0,1.0>", OP1((static_cast<bounded_float<0.0, 1.0>>(x))), T {2.0});
    }
    {
        const char* tname {"bf<-1.0f,1.0f>"};
        using T = bounded_float<-1.0f, 1.0f>;
        CASE2("1 + 1 (domain)", OP2(x + y), T {1.0f}, T {1.0f});
        CASE2("-1 - 1 (domain)", OP2(x - y), T {-1.0f}, T {1.0f});
        CASE2("1 / 0", OP2(x / y), T {1.0f}, T {0.0f});
        CASE2("-1 / 0", OP2(x / y), T {-1.0f}, T {0.0f});
        CASE2("1 / 0.5 (domain)", OP2(x / y), T {1.0f}, T {0.5f});
    }
}

template <typename T, typename B, typename Narrow>
void run_conv(const char* tname, const char* label)
{
    CASE1(label, OP1(static_cast<Narrow>(x)), std::numeric_limits<T>::max());
}

template <typename T, typename B, typename Narrow>
void run_conv_min(const char* tname, const char* label)
{
    CASE1(label, OP1(static_cast<Narrow>(x)), std::numeric_limits<T>::min());
}

void run_literals()
{
    const char* tname {"literal"};
    #define LIT(label, expr)                                                         \
        do                                                                           \
        {                                                                            \
            constexpr auto ce {sn_ce<[] { return capture([] { return expr; }); }>()}; \
            const auto rt {capture([] { return expr; })};                            \
            report(tname, label, ce, rt);                                            \
        } while (false)
    LIT("256_u8", 256_u8);
    LIT("65536_u16", 65536_u16);
    LIT("4294967296_u32", 4294967296_u32);
    LIT("128_i8", 128_i8);
    LIT("32768_i16", 32768_i16);
    LIT("2147483648_i32", 2147483648_i32);
    LIT("9223372036854775808_i64", 9223372036854775808_i64);
    LIT("340282366920938463463374607431768211456_u128", 340282366920938463463374607431768211456_u128);
    LIT("170141183460469231731687303715884105728_i128", 170141183460469231731687303715884105728_i128);
    LIT("1e39_f32", 1e39_f32);
    LIT("3.5e38_f32", 3.5e38_f32);
}

void run_bytes()
{
    const char* tname {"bytes"};
    static constexpr std::array<std::byte, 3> three {};
    constexpr auto ce {sn_ce<[] { return capture([] { return from_be_bytes<u32>(std::span<const std::byte> {three}); }); }>()};
    const auto rt {capture([] { return from_be_bytes<u32>(std::span<const std::byte> {three}); })};
    report(tname, "from_be_bytes<u32>(3 bytes)", ce, rt);
    constexpr auto ce2 {sn_ce<[] { return capture([] { return from_le_bytes<u64>(std::span<const std::byte> {three}); }); }>()};
    const auto rt2 {capture([] { return from_le_bytes<u64>(std::span<const std::byte> {three}); })};
    report(tname, "from_le_bytes<u64>(3 bytes)", ce2, rt2);
    constexpr auto ce3 {sn_ce<[] { return capture([] { return from_ne_bytes<u16>(std::span<const std::byte> {three}); }); }>()};
    const auto rt3 {capture([] { return from_ne_bytes<u16>(std::span<const std::byte> {three}); })};
    report(tname, "from_ne_bytes<u16>(3 bytes)", ce3, rt3);
}

int main()
{
    run_float<f32, float>("f32");
    run_float<f64, double>("f64");
    run_cmath<f32, float>("f32");
    run_cmath<f64, double>("f64");
    run_bounded();

    using u128b = boost::int128::uint128;
    using i128b = boost::int128::int128;
    run_conv<u16, std::uint16_t, std::uint8_t>("u16", "max -> uint8_t");
    run_conv<u32, std::uint32_t, std::uint8_t>("u32", "max -> uint8_t");
    run_conv<u32, std::uint32_t, std::uint16_t>("u32", "max -> uint16_t");
    run_conv<u64, std::uint64_t, std::uint8_t>("u64", "max -> uint8_t");
    run_conv<u64, std::uint64_t, std::uint16_t>("u64", "max -> uint16_t");
    run_conv<u64, std::uint64_t, std::uint32_t>("u64", "max -> uint32_t");
    run_conv<u128, u128b, std::uint8_t>("u128", "max -> uint8_t");
    run_conv<u128, u128b, std::uint16_t>("u128", "max -> uint16_t");
    run_conv<u128, u128b, std::uint32_t>("u128", "max -> uint32_t");
    run_conv<u128, u128b, std::uint64_t>("u128", "max -> uint64_t");
    run_conv<sat_u16, std::uint16_t, std::uint8_t>("sat_u16", "max -> uint8_t");
    run_conv<i16, std::int16_t, std::int8_t>("i16", "max -> int8_t");
    run_conv<i32, std::int32_t, std::int8_t>("i32", "max -> int8_t");
    run_conv<i32, std::int32_t, std::int16_t>("i32", "max -> int16_t");
    run_conv<i64, std::int64_t, std::int8_t>("i64", "max -> int8_t");
    run_conv<i64, std::int64_t, std::int16_t>("i64", "max -> int16_t");
    run_conv<i64, std::int64_t, std::int32_t>("i64", "max -> int32_t");
    run_conv<i128, i128b, std::int8_t>("i128", "max -> int8_t");
    run_conv<i128, i128b, std::int16_t>("i128", "max -> int16_t");
    run_conv<i128, i128b, std::int32_t>("i128", "max -> int32_t");
    run_conv<i128, i128b, std::int64_t>("i128", "max -> int64_t");
    run_conv_min<i16, std::int16_t, std::int8_t>("i16", "min -> int8_t");
    run_conv_min<i32, std::int32_t, std::int8_t>("i32", "min -> int8_t");
    run_conv_min<i32, std::int32_t, std::int16_t>("i32", "min -> int16_t");
    run_conv_min<i64, std::int64_t, std::int8_t>("i64", "min -> int8_t");
    run_conv_min<i64, std::int64_t, std::int16_t>("i64", "min -> int16_t");
    run_conv_min<i64, std::int64_t, std::int32_t>("i64", "min -> int32_t");
    run_conv_min<i128, i128b, std::int8_t>("i128", "min -> int8_t");
    run_conv_min<i128, i128b, std::int16_t>("i128", "min -> int16_t");
    run_conv_min<i128, i128b, std::int32_t>("i128", "min -> int32_t");
    run_conv_min<i128, i128b, std::int64_t>("i128", "min -> int64_t");

    run_literals();
    run_bytes();

    std::printf("cases %d, not constant %d, type differs %d, message differs %d, constant without error %d\n",
                n_cases, n_not_const, n_diff_type, n_diff_msg, n_const_noerr);
    return (n_diff_type + n_diff_msg + n_const_noerr) != 0 ? 1 : 0;
}
