// HX-01 constant-evaluation probe (validator).
// By contract an erroring conversion in constant evaluation is a compile error.
// If this TU builds, the out-of-range conversion was accepted at compile time.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

constexpr bounded_uint<0U, 100000U> src {u32 {65580U}};
constexpr auto dst {static_cast<bounded_uint<0U, 255U>>(src)};

int main()
{
    std::printf("constant evaluation accepted the conversion; result %u\n",
                static_cast<unsigned>(static_cast<std::uint8_t>(static_cast<u8>(dst))));
    return 1;
}
