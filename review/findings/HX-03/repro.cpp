// HX-03: the library's arithmetic operators do not compile when exceptions are disabled, although
// runtime errors are routed through boost::throw_exception (detail/throw_exception.hpp).

#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>

using namespace boost::safe_numbers;

int main()
{
    const auto a {sn::opaque(u8 {1}) + u8 {2}};
    const auto b {sn::opaque(sat_u8 {250}) + sat_u8 {10}};
    const auto c {sn::opaque(i32 {-6}) * i32 {7}};
    const auto d {sn::opaque(f64 {84.0}) / f64 {2.0}};
    if (static_cast<std::uint8_t>(a) != 3 || static_cast<std::uint8_t>(b) != 255 ||
        static_cast<std::int32_t>(c) != -42 || static_cast<double>(d) != 42.0)
    {
        std::printf("VIOLATION: wrong value from an operator built without exceptions\n");
        return 1;
    }
    std::printf("ok: the operators compile and run with exceptions disabled\n");
    return 0;
}
