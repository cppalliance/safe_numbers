#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include "oracle/constexpr_probe.hpp"
#include <cstdio>
using namespace boost::safe_numbers;

template <typename T, int N>
constexpr int parse_ec(const char (&s)[N], unsigned init)
{
    T v {static_cast<std::uint8_t>(init)};
    const auto r {boost::charconv::from_chars(s, s + N - 1, v)};
    return static_cast<int>(r.ec);
}

constexpr int a {parse_ec<bounded_uint<0U, 20U>>("15", 12)};
constexpr int c {parse_ec<u8>("300", 12)};

int main()
{
    std::printf("in-range constant: %d\n", (int)SN_IS_CONSTANT(parse_ec<bounded_uint<0U, 20U>>("15", 12)));
    std::printf("u8 300 constant: %d (ec=%d)\n", (int)SN_IS_CONSTANT(parse_ec<u8>("300", 12)), c);
    std::printf("bounded 25 constant: %d\n", (int)SN_IS_CONSTANT(parse_ec<bounded_uint<0U, 20U>>("25", 12)));
    std::printf("bounded<10,20> abc constant: %d\n", (int)SN_IS_CONSTANT(parse_ec<bounded_uint<10U, 20U>>("abc", 12)));
}
