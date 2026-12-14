#include <boost/safe_numbers.hpp>
#include <algorithm>
#include <numeric>
#include <vector>
#include <unordered_set>
#include <functional>
#include <iostream>
using namespace boost::safe_numbers;
template <typename F> void show(const char* what, F f)
{
    try { f(); }
    catch (const std::overflow_error& e) { std::cout << what << " -> overflow_error: " << e.what() << "\n"; }
    catch (const std::domain_error& e) { std::cout << what << " -> domain_error: " << e.what() << "\n"; }
    catch (const std::exception& e) { std::cout << what << " -> other: " << e.what() << "\n"; }
}
int main()
{
    std::vector<u32> v {u32{3U}, u32{1U}, u32{2U}};
    std::sort(v.begin(), v.end());
    const auto sum {std::accumulate(v.begin(), v.end(), u32{0U})};
    std::unordered_set<u32> s {u32{1U}};
    std::cout << "sort/accumulate/unordered_set ok, sum=" << sum << " size=" << s.size() << "\n";
#if TEST == 1
    volatile std::uint32_t a {65536U}, b {65537U};
    show("lcm(u32 65536, 65537)", [&]{ std::cout << "lcm(u32 65536, 65537) = " << lcm(u32{a}, u32{b}) << " (exact 4295032832 > 2^32-1)\n"; });
    volatile std::int8_t c {64}, d {3};
    show("lcm(i8 64, 3)", [&]{ std::cout << "lcm(i8 64, 3) = " << lcm(i8{c}, i8{d}) << " (exact 192 > 127)\n"; });
#elif TEST == 2
    volatile std::uint8_t x {40};
    bounded_uint<0U, 50U> bv {u8{x}};
    show("bit_ceil(bounded_uint<0,50>{40})", [&]{ const auto r {bit_ceil(bv)}; std::cout << "bit_ceil returned " << r << "\n"; });
#elif TEST == 3
    volatile std::uint8_t x {12};
    bounded_uint<10U, 20U> bv {u8{x}};
    show("bit_floor(bounded_uint<10,20>{12})", [&]{ const auto r {bit_floor(bv)}; std::cout << "bit_floor returned " << r << "\n"; });
#endif
    return 0;
}
