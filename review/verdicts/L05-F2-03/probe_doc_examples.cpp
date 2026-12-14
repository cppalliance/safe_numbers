// The four build-error examples of compile_time_checks.adoc:66-69, one per -DEX=n.
#include <boost/safe_numbers.hpp>
#include <cstdint>
using namespace boost::safe_numbers;
#if EX == 1
u32 bad_div() { return u32 {10U} / u32 {0U}; }
#elif EX == 2
u8 bad_add() { return u8 {200U} + u8 {100U}; }
#elif EX == 3
u32 bad_shift() { return u32 {1U} << u32 {40U}; }
#elif EX == 4
i32 bad_min() { return i32 {INT32_MIN} / i32 {-1}; }
#endif
