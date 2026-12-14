#include <boost/safe_numbers/literals.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
constexpr auto a {18446744073709551871_u8};
constexpr auto b {18446744073709551616_u64};
constexpr auto c {18446744073709551617_i64};
constexpr auto d {340282366920938463463374607431768211457_u32}; // 2^128 + 1
static_assert(a == u8{255});
static_assert(b == u64{0});
static_assert(c == i64{1});
static_assert(d == u32{1});
int main() { std::printf("compiled\n"); }
