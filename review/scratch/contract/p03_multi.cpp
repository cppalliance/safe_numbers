#include <boost/safe_numbers.hpp>
#include <iostream>
#include <sstream>
#include <limits>
#include <cstring>
using namespace boost::safe_numbers;
template <typename F> void show(const char* what, F f)
{
    try { f(); }
    catch (const std::overflow_error& e) { std::cout << what << " -> overflow_error: " << e.what() << "\n"; }
    catch (const std::underflow_error& e) { std::cout << what << " -> underflow_error: " << e.what() << "\n"; }
    catch (const std::domain_error& e) { std::cout << what << " -> domain_error: " << e.what() << "\n"; }
    catch (const std::invalid_argument& e) { std::cout << what << " -> invalid_argument: " << e.what() << "\n"; }
    catch (const std::exception& e) { std::cout << what << " -> other exception: " << e.what() << "\n"; }
}
int main()
{
    std::cout << std::boolalpha;
#if TEST == 1
    volatile std::uint8_t one {1}, nine {9};
    auto r = shl<overflow_policy::widen>(u8{one}, u8{one});
    std::cout << "shl<widen>(1,1) = " << r << " type_is_u8=" << std::is_same_v<decltype(r), u8> << "\n";
#elif TEST == 2
    volatile std::int8_t a {127}, b {-128};
    show("abs_diff(i8 127,-128)", [&]{ std::cout << abs_diff(i8{a}, i8{b}) << "\n"; });
#elif TEST == 3
    volatile std::uint32_t a {10}, z {0};
    show("div_ceil(10,0)", [&]{ std::cout << div_ceil(u32{a}, u32{z}) << "\n"; });
#elif TEST == 4
    volatile std::uint8_t a {255}, b {2};
    show("next_multiple_of(u8 255,2)", [&]{ std::cout << next_multiple_of(u8{a}, u8{b}) << "\n"; });
#elif TEST == 5
    volatile std::int32_t a {7}, b {2};
    std::cout << "div_ceil(i32 7,2) = " << div_ceil(i32{a}, i32{b}) << "\n";
#elif TEST == 6
    // from_chars failure semantics
    u32 v {77U};
    const char* bad = "xyz";
    auto r = boost::charconv::from_chars(bad, bad + 3, v);
    std::cout << "from_chars(\"xyz\") ec_invalid=" << (r.ec == std::errc::invalid_argument) << " value_after=" << v << "\n";
    u8 w {77U};
    const char* big = "256";
    auto r2 = boost::charconv::from_chars(big, big + 3, w);
    std::cout << "from_chars(\"256\"->u8) ec_range=" << (r2.ec == std::errc::result_out_of_range) << " value_after=" << w << "\n";
    bounded_uint<10U, 20U> bv {u8{15U}};
    show("bounded from_chars(\"xyz\")", [&]{ auto r3 = boost::charconv::from_chars(bad, bad + 3, bv); std::cout << "no throw, ec_invalid=" << (r3.ec == std::errc::invalid_argument) << " value=" << bv << "\n"; });
    const char* oob = "25";
    show("bounded from_chars(\"25\" into [10,20])", [&]{ auto r4 = boost::charconv::from_chars(oob, oob + 2, bv); std::cout << "no throw, ec=" << static_cast<int>(r4.ec) << " value=" << bv << "\n"; });
    f64 fv {1.5};
    auto r5 = boost::charconv::from_chars(bad, bad + 3, fv);
    std::cout << "f64 from_chars(\"xyz\") ec_invalid=" << (r5.ec == std::errc::invalid_argument) << " value_after=" << fv << "\n";
    const char* inf = "inf"; const char* huge = "1e400";
    auto r6 = boost::charconv::from_chars(inf, inf + 3, fv);
    std::cout << "f64 from_chars(\"inf\") ec=" << static_cast<int>(r6.ec) << " value_after=" << fv << "\n";
    fv = f64{1.5};
    auto r7 = boost::charconv::from_chars(huge, huge + 5, fv);
    std::cout << "f64 from_chars(\"1e400\") ec_range=" << (r7.ec == std::errc::result_out_of_range) << " value_after=" << fv << "\n";
#elif TEST == 7
    { std::istringstream is("300"); u8 v {7U}; show("u8 >> \"300\"", [&]{ is >> v; std::cout << "u8 >> \"300\": value=" << v << " fail=" << is.fail() << "\n"; }); }
    { std::istringstream is("-5"); u32 v {7U}; show("u32 >> \"-5\"", [&]{ is >> v; std::cout << "value=" << v << " fail=" << is.fail() << "\n"; }); }
    { std::istringstream is(" -5"); u32 v {7U}; show("u32 >> \" -5\"", [&]{ is >> v; std::cout << "u32 >> \" -5\": value=" << v << " fail=" << is.fail() << "\n"; }); }
    { std::istringstream is("abc"); u32 v {7U}; show("u32 >> \"abc\"", [&]{ is >> v; std::cout << "u32 >> \"abc\": value=" << v << " fail=" << is.fail() << "\n"; }); }
    { std::istringstream is("99999999999"); u32 v {7U}; show("u32 >> big", [&]{ is >> v; std::cout << "u32 >> \"99999999999\": value=" << v << " fail=" << is.fail() << "\n"; }); }
    { std::istringstream is("200"); i8 v {7}; show("i8 >> \"200\"", [&]{ is >> v; std::cout << "i8 >> \"200\": value=" << v << " fail=" << is.fail() << "\n"; }); }
    { std::istringstream is("abc"); bounded_uint<10U, 20U> v {u8{15U}}; show("bounded[10,20] >> \"abc\"", [&]{ is >> v; std::cout << "bounded >> \"abc\": value=" << v << " fail=" << is.fail() << "\n"; }); }
    { std::istringstream is("25"); bounded_uint<10U, 20U> v {u8{15U}}; show("bounded[10,20] >> \"25\"", [&]{ is >> v; std::cout << "bounded >> \"25\": value=" << v << " fail=" << is.fail() << "\n"; }); }
    { std::istringstream is("nan"); f64 v {1.0}; show("f64 >> \"nan\"", [&]{ is >> v; std::cout << "f64 >> \"nan\": value=" << v << " fail=" << is.fail() << "\n"; }); }
#elif TEST == 8
    volatile double m {std::numeric_limits<double>::max()};
    show("f64 max+max", [&]{ auto r = f64{m} + f64{m}; std::cout << "f64 max+max returned " << static_cast<double>(r) << " (no throw)\n"; });
    volatile double z {0.0}, o {1.0};
    show("f64 1/0", [&]{ auto r = f64{o} / f64{z}; std::cout << "f64 1/0 returned " << static_cast<double>(r) << " (no throw)\n"; });
    volatile double qn {std::numeric_limits<double>::quiet_NaN()};
    show("f64 nan+1", [&]{ auto r = f64{qn} + f64{o}; std::cout << "f64 nan+1 returned " << static_cast<double>(r) << " (no throw)\n"; });
    auto ov = overflowing_add(f64{m}, f64{m});
    std::cout << "overflowing_add(max,max).second = " << ov.second << "\n";
#elif TEST == 9
    volatile std::int64_t big {std::numeric_limits<std::int64_t>::max()};
    show("static_cast<float>(i64 max)", [&]{ std::cout << static_cast<float>(i64{big}) << "\n"; });
    show("static_cast<double>(i64 max)", [&]{ std::cout << static_cast<double>(i64{big}) << "\n"; });
    volatile std::uint32_t two {2};
    show("static_cast<bool>(u32{2})", [&]{ std::cout << static_cast<bool>(u32{two}) << "\n"; });
    show("if (u8{2})", [&]{ if (u8{static_cast<std::uint8_t>(two)}) { std::cout << "u8{2} is truthy\n"; } });
    u8 t(300); std::cout << "u8(300) = " << t << "\n";
    u32 d(3.9); std::cout << "u32(3.9) = " << d << "\n";
    i8 n(-1000); std::cout << "i8(-1000) = " << n << "\n";
    u8 neg(-1); std::cout << "u8(-1) = " << neg << "\n";
    bounded_uint<0U, 100U> bb(300); std::cout << "bounded_uint<0,100>(300) = " << bb << "\n";
#elif TEST == 10
    volatile std::uint32_t a {65536U * 3U}, b {65536U * 5U};
    show("lcm(u32 196608, 327680)", [&]{ std::cout << "lcm = " << lcm(u32{a}, u32{b}) << " (exact 983040*65536... = " << (unsigned long long)a / 65536ULL * b << ")\n"; });
    volatile std::int8_t mn {-128}, zz {0};
    show("gcd(i8 MIN, 0)", [&]{ std::cout << "gcd(i8 -128, 0) = " << gcd(i8{mn}, i8{zz}) << "\n"; });
    volatile std::uint8_t two {2}, eight {8};
    show("ipow(u8 2, 8)", [&]{ std::cout << ipow(u8{two}, u8{eight}) << "\n"; });
    volatile double huge {1e30};
    show("lround(f64 1e30)", [&]{ std::cout << "lround(1e30) = " << lround(f64{huge}) << "\n"; });
    volatile double m1 {-1.0};
    show("sqrt(sat_f64 -1)", [&]{ std::cout << "sqrt(sat_f64{-1}) = " << sqrt(sat_f64{m1}) << "\n"; });
    volatile std::int8_t i8min {-128}, m1i {-1};
    std::cout << "checked_mod(i8 MIN,-1).has_value = " << checked_mod(i8{i8min}, i8{m1i}).has_value() << "\n";
    std::cout << "noexcept(ipow) = " << noexcept(ipow(u8{}, u8{})) << " noexcept(abs_diff i8) = " << noexcept(abs_diff(i8{}, i8{})) << "\n";
#endif
    return 0;
}
