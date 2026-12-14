#include <boost/safe_numbers.hpp>
#include <cstdio>
int main()
{
#ifdef BOOST_INT128_HAS_INT128
    std::printf("HAS_INT128 defined\n");
#else
    std::printf("HAS_INT128 not defined\n");
#endif
#ifdef BOOST_SAFE_NUMBERS_HAS_INT128_SIGNED_INTRIN_MUL
    std::printf("signed intrin mul for int128\n");
#else
    std::printf("no signed intrin mul for int128\n");
#endif
    return 0;
}
