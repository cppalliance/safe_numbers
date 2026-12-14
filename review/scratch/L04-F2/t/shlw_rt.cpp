#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
using namespace boost::safe_numbers;
int main()
{
    const u8 a {sn::opaque(std::uint8_t {1})};
    const u8 b {sn::opaque(std::uint8_t {7})};
    std::printf("calling shl<widen>(1, 7)\n");
    std::fflush(stdout);
    const auto r {shl<overflow_policy::widen>(a, b)};
    std::printf("returned %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r)));
    const u8 c {sn::opaque(std::uint8_t {200})};
    const auto r2 {shl<overflow_policy::widen>(a, c)};
    std::printf("shl<widen>(1, 200) returned %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r2)));
    const auto r3 {shr<overflow_policy::widen>(a, c)};
    std::printf("shr<widen>(1, 200) returned %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r3)));
    return 0;
}
