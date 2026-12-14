#include <boost/safe_numbers/simd.hpp>
#include <ostream>
#include <cstdio>
using namespace boost::safe_numbers;
struct plain { int x; };
template <typename T>
concept stream_insertable = requires (std::ostream& os, const T& v) { os << v; };
int main()
{
    std::printf("plain struct: %d\n", static_cast<int>(stream_insertable<plain>));
#if CASE == 1
    std::printf("u32: %d\n", static_cast<int>(stream_insertable<u32>));
#elif CASE == 2
    std::printf("simd::vec<u32, 4>: %d\n", static_cast<int>(stream_insertable<simd::vec<u32, 4>>));
#endif
}
