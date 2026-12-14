#include <boost/safe_numbers/simd.hpp>
#include <cstdio>
int main()
{
    using namespace boost::safe_numbers;
#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
    std::printf("backend: std::simd\n");
#else
    std::printf("backend: array\n");
#endif
    simd::vec<u32, 4> a {u32{7}};
    const auto b {a + a};
    std::printf("%u native u8 lanes=%d\n", static_cast<unsigned>(static_cast<std::uint32_t>(b[3])), static_cast<int>(simd::vec<u8>::size()));
    return 0;
}
