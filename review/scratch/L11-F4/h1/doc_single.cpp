#include "../../../../extra/single_include/boost/safe_numbers.hpp"
#include <cstdint>
using namespace boost::safe_numbers;
#if SN_CASE == 1
u32 bad_div()  { return u32{10} / u32{0}; }
#elif SN_CASE == 2
u8  bad_add()  { return u8{200} + u8{100}; }
#elif SN_CASE == 3
u32 bad_shift(){ return u32{1} << u32{40}; }
#elif SN_CASE == 4
i32 bad_min()  { return i32{INT32_MIN} / i32{-1};}
#elif SN_CASE == 5
u32 ok(u32 a, u32 b) { return a / b; }
u8  ok_sat() { return saturating_add(u8{200}, u8{100}); }
#endif
int main() { return 0; }
