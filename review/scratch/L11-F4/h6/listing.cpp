// compile_time_checks.adoc:62-73, the listing of the page as one translation unit
#include <boost/safe_numbers.hpp>
#include <cstdint>
using namespace boost::safe_numbers;

u32 bad_div()  { return u32{10} / u32{0}; }        // build error: unsigned division by zero
u8  bad_add()  { return u8{200} + u8{100}; }       // build error: unsigned addition overflow
u32 bad_shift(){ return u32{1} << u32{40}; }       // build error: unsigned left shift past type width
i32 bad_min()  { return i32{INT32_MIN} / i32{-1};} // build error: signed division overflow (min / -1)

u32 ok(u32 a, u32 b) { return a / b; }             // fine: runtime operands, no check emitted
u8  ok_sat() { return saturating_add(u8{200}, u8{100}); } // fine: saturate defines this as 255
int main() { return 0; }
