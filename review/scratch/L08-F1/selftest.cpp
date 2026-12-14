// Driver self-test: a deliberately wrong scalar side must be reported
#include "drv.hpp"
#define L2(expr) [](const auto& a, const auto& b) { using namespace boost::safe_numbers; using namespace boost::safe_numbers::simd; return expr; }
int main()
{
    using T = bsn::u8;
    std::vector<std::pair<std::array<std::uint8_t, 4>, std::array<std::uint8_t, 4>>> in {};
    in.push_back({{1, 2, 3, 4}, {1, 1, 1, 1}});
    in.push_back({{1, 2, 255, 4}, {1, 1, 1, 1}});
    drv::check2<T, 4>("same", "throw", in, L2(a + b));
    const auto base {drv::g_mismatches};
    drv::check2<T, 4>("value differs", "throw", in, L2(a + b), L2(saturating_add(a, b)));
    drv::check2<T, 4>("mask differs", "throw", in, L2(a < b), L2(a <= b));
    std::printf("base=%ld total=%ld (expect 0 and 3)\n", base, drv::g_mismatches);
    return (base == 0 && drv::g_mismatches == 3) ? 0 : 1;
}
