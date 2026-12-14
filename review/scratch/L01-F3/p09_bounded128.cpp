// H6: text paths of bounded types on a 128-bit basis (gap left by L01-F1 and L01-F2).
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <boost/safe_numbers/format.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdio>
#include <format>
#include <sstream>
#include <string>

using namespace boost::safe_numbers;
using boost::int128::uint128;
using boost::int128::int128;

using bu = bounded_uint<uint128 {0, 10}, uint128 {2, 0}>;                 // [10, 2^65]
using bi = bounded_int<int128 {-2, 0}, int128 {2, 0}>;                    // [-2^65, 2^65]
using bu0 = bounded_uint<uint128 {0, 0}, uint128 {1, 0}>;                 // [0, 2^64]

template <typename T>
std::string show(const T v)
{
    char buf[64];
    const auto r {boost::charconv::to_chars(buf, buf + 64, v)};
    return std::string {buf, r.ptr};
}

template <typename T>
void fc(const char* name, const char* text, const int base = 10)
{
    T v {static_cast<boost::safe_numbers::detail::underlying_type_t<T>>(11)};
    try
    {
        const auto r {boost::charconv::from_chars(text, text + std::strlen(text), v, base)};
        std::printf("from_chars %-4s [%s] base %d: ec %d consumed %td value %s\n", name, text, base, static_cast<int>(r.ec), r.ptr - text, show(v).c_str());
    }
    catch (const std::exception& e)
    {
        std::printf("from_chars %-4s [%s] base %d: throws %s; value %s\n", name, text, base, e.what(), show(v).c_str());
    }
}

template <typename T>
void ex(const char* name, const char* text)
{
    T v {static_cast<boost::safe_numbers::detail::underlying_type_t<T>>(11)};
    std::istringstream is {text};
    try
    {
        is >> v;
        std::printf("extract %-4s [%s]: fail %d eof %d value %s\n", name, text, static_cast<int>(is.fail()), static_cast<int>(is.eof()), show(v).c_str());
    }
    catch (const std::exception& e)
    {
        std::printf("extract %-4s [%s]: throws %s; value %s\n", name, text, e.what(), show(v).c_str());
    }
}

int main()
{
    const char* texts[] {"10", "9", "36893488147419103232", "36893488147419103233", "340282366920938463463374607431768211455", "340282366920938463463374607431768211456",
                         "-5", "abc", "", "0", "18446744073709551616", "-36893488147419103232", "-36893488147419103233", " 12", "+12"};
    for (const auto t : texts)
    {
        fc<bu>("bu", t);
        fc<bi>("bi", t);
        fc<bu0>("bu0", t);
        ex<bu>("bu", t);
        ex<bi>("bi", t);
        ex<bu0>("bu0", t);
    }
    fc<bu>("bu", "20000000000000000", 16);
    fc<bu>("bu", "20000000000000001", 16);
    const bu a {uint128 {2, 0}};
    const bi b {int128 {-2, 0}};
    std::ostringstream os {};
    os << a << ' ' << b << ' ' << std::hex << std::showbase << a << ' ' << b;
    std::printf("stream: %s\n", os.str().c_str());
    std::printf("format: %s\n", std::format("{} {} {:#x} {:>45} {:+}", a, b, a, b, a).c_str());
    char buf[200];
    for (const int base : {2, 8, 10, 16, 36})
    {
        const auto r1 {boost::charconv::to_chars(buf, buf + 200, a, base)};
        const auto n1 {r1.ptr - buf};
        const auto r2 {boost::charconv::to_chars(buf + 100, buf + 200, b, base)};
        std::printf("to_chars base %d: [%.*s] [%.*s]\n", base, static_cast<int>(n1), buf, static_cast<int>(r2.ptr - buf - 100), buf + 100);
    }
    return 0;
}
