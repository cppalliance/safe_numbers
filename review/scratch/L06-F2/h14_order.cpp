#include <boost/safe_numbers/functional.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <boost/safe_numbers/format.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <boost/safe_numbers/bit.hpp>
#include <boost/safe_numbers/integer_utilities.hpp>
#include <boost/safe_numbers/bounded_floats.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/limits.hpp>
#include <sstream>
#include <format>
#include <cstdio>
int main()
{
    using namespace boost::safe_numbers;
    const bounded_float<0.0, 1.0> a {0.25};
    const bounded_uint<0U, 100U> c {static_cast<std::uint8_t>(40)};
    const bounded_int<-100, 100> d {static_cast<std::int8_t>(-5)};
    std::ostringstream os;
    os << a << ' ' << c << ' ' << d;
    std::istringstream is {"0.5 7 -9"};
    auto a2 {a}; auto c2 {c}; auto d2 {d};
    is >> a2 >> c2 >> d2;
    char buf[64] {};
    const auto r1 {boost::charconv::to_chars(buf, buf + 64, c)};
    const auto r2 {boost::charconv::to_chars(r1.ptr, buf + 64, d)};
    const auto r3 {boost::charconv::to_chars(r2.ptr, buf + 64, a)};
    const auto f {std::format("{} {} {}", a, c, d)};
    const auto h {std::hash<bounded_float<0.0, 1.0>> {}(a) ^ std::hash<bounded_uint<0U, 100U>> {}(c) ^ std::hash<bounded_int<-100, 100>> {}(d)};
    std::printf("%s|%s|%.*s|%d %d %u %u %d\n", os.str().c_str(), f.c_str(), static_cast<int>(r3.ptr - buf), buf, bit_width(c), popcount(c),
                static_cast<unsigned>(static_cast<std::uint8_t>(abs_diff(c, c2))), static_cast<unsigned>(static_cast<std::uint8_t>((std::numeric_limits<bounded_uint<0U, 100U>>::max)())),
                static_cast<int>(static_cast<std::int8_t>(d2)) + static_cast<int>(static_cast<double>(a2) * 2.0) + static_cast<int>(h % 1U));
    return 0;
}
