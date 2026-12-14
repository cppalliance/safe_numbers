// The four build-error examples of compile_time_checks.adoc:66-69, one per SN_CASE (lines 9, 12, 15, 18).
#include <boost/safe_numbers.hpp>
#include <cstdint>

using namespace boost::safe_numbers;

#if SN_CASE == 1
u32 bad()
{ return u32{10} / u32{0}; }
#elif SN_CASE == 2
u8 bad()
{ return u8{200} + u8{100}; }
#elif SN_CASE == 3
u32 bad()
{ return u32{1} << u32{40}; }
#elif SN_CASE == 4
i32 bad()
{ return i32{INT32_MIN} / i32{-1}; }
#endif

int main()
{
    return 0;
}
