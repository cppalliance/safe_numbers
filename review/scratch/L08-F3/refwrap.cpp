#include <boost/safe_numbers/simd.hpp>
#include <functional>
using namespace boost::safe_numbers;
int main()
{
    simd::vec<u32, 4> a {u32 {1}};
    simd::vec<u32, 4> b {u32 {2}};
#if CASE == 1
    const auto m {a == std::ref(b)};          // comparison through the hidden friend
    return any_of(m) ? 1 : 0;
#elif CASE == 2
    const auto c {a + std::ref(b)};           // arithmetic
    return static_cast<std::uint32_t>(c[0]) == 3U ? 0 : 1;
#elif CASE == 3
    u32 x {1}; u32 y {2};
    const auto z {x + std::ref(y)};           // scalar arithmetic
    return static_cast<std::uint32_t>(z) == 3U ? 0 : 1;
#endif
}
