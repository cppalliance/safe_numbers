#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;

template <typename T> constexpr T mk(long long v) { return T {static_cast<typename T::basis_type>(v)}; }
template <typename T> constexpr T mx() { return T {std::numeric_limits<typename T::basis_type>::max()}; }
int g_n {0};
template <typename X> [[gnu::noinline]] void sink(const X&) { ++g_n; }

#if V == 1
void f() { sink(abs_diff(u32 {0U}, u32 {UINT32_MAX})); }
#elif V == 2
void f() { sink(abs_diff(mk<u32>(0), mx<u32>())); }
#elif V == 3
template <typename T> void g() { sink(abs_diff(mk<T>(0), mx<T>())); }
void f() { g<u32>(); }
#elif V == 4
template <typename T> void g() { sink(mx<T>() - mx<T>()); sink(abs_diff(mk<T>(0), mx<T>())); }
void f() { g<u32>(); }
#elif V == 5
template <typename T> void g() { sink(div_ceil(mx<T>(), mk<T>(2))); sink(next_multiple_of(mk<T>(7), mk<T>(7))); sink(abs_diff(mk<T>(0), mx<T>())); }
void f() { g<u32>(); }
#elif V == 6
void f() { sink(abs_diff(u32 {0U}, u32 {7U})); sink(abs_diff(u32 {1U}, u32 {7U})); }
#elif V == 7
void f() { sink(u32 {3U} + u32 {4U}); sink(abs_diff(u32 {0U}, u32 {7U})); }
#elif V == 8
void f() { const u32 a {0U}; const u32 b {7U}; sink(a + b); sink(a > b ? a - b : b - a); }
#elif V == 9
void f() { const u32 a {0U}; const u32 b {7U}; sink(b); u32 m {0U}; if (a != u32 {0U}) { m = b / a; } sink(m); }
#elif V == 10
void f() { sink(abs_diff(u32 {0U}, std::numeric_limits<u32>::max())); }
#elif V == 11
using namespace boost::safe_numbers::literals;
void f() { sink(abs_diff(0_u32, 5_u32)); }
#elif V == 12
using namespace boost::safe_numbers::literals;
void f() { const auto a {0_u32}; const auto b {5_u32}; sink(a > b ? a - b : b - a); }
#elif V == 13
using namespace boost::safe_numbers::literals;
void f() { const auto total {100_u32}; const auto count {0_u32}; auto mean {0_u32}; if (count != 0_u32) { mean = total / count; } sink(mean); }
#elif V == 14
#include <algorithm>
using namespace boost::safe_numbers::literals;
void f() { const auto a {0_u32}; const auto b {5_u32}; sink(std::max(a, b) - std::min(a, b)); }
#elif V == 15
using namespace boost::safe_numbers::literals;
void f() { sink(div_ceil(10_u32, 3_u32)); sink(next_multiple_of(7_u32, 7_u32)); sink(ipow(2_u32, 10_u32)); }
#elif V == 16
void f() { const auto lo {std::numeric_limits<u8>::min()}; const auto hi {std::numeric_limits<u8>::max()}; sink(lo > hi ? lo - hi : hi - lo); }
#elif V == 17
void f() { const auto lo {std::numeric_limits<i32>::min()}; auto q {std::numeric_limits<i32>::max()}; if (lo != std::numeric_limits<i32>::min()) { q = lo / i32 {-1}; } sink(q); }
#elif V == 18
void f() { const auto lo {std::numeric_limits<u16>::min()}; auto r {u16 {std::uint16_t {0}}}; if (lo != std::numeric_limits<u16>::min()) { r = u16 {std::uint16_t {1}} / lo; } sink(r); }
#endif

int main()
{
    f();
    std::puts("ok");
    return 0;
}
