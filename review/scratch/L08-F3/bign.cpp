#include <boost/safe_numbers/simd.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
#ifndef BIGN
#define BIGN 257
#endif
int main()
{
    simd::vec<u8, BIGN> a {u8{1}};
    simd::vec<u8, BIGN> b {u8{2}};
    const auto c {a + b};
    std::printf("%d\n", static_cast<int>(static_cast<std::uint8_t>(c[BIGN - 1])));
    return static_cast<std::uint8_t>(c[BIGN - 1]) == 3 ? 0 : 1;
}
