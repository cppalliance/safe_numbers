// gcc-ubsan witness: a bounded_uint whose storage is forged out of its domain must trap at the
// next conversion, because GCC lowers BOOST_SAFE_NUMBERS_ASSUME to __builtin_unreachable(), which
// -fsanitize=undefined checks (PLAN 2.5). The selftest expects a UBSan report and no "returned".

#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <cstring>

using namespace boost::safe_numbers;

int main()
{
    bounded_uint<10U, 20U> b {u8 {sn::opaque(std::uint8_t {15})}};
    const std::uint8_t forged {sn::opaque(std::uint8_t {200})};
    static_assert(sizeof(b) == sizeof(forged));
    std::memcpy(static_cast<void*>(&b), &forged, sizeof(forged));
    const auto v {static_cast<std::uint8_t>(sn::opaque(b))};
    std::printf("returned %d\n", static_cast<int>(v));
    return 0;
}
