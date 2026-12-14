// H6: which cross-family conversions out of bounded integer types compile
#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
int main()
{
    const bounded_int<-100, 100> s {static_cast<std::int8_t>(-5)};
    const bounded_uint<0U, 200U> u {static_cast<std::uint8_t>(200)};
#if CASE == 1
    const auto r {static_cast<u32>(s)};
#elif CASE == 2
    const auto r {static_cast<std::uint32_t>(s)};
#elif CASE == 3
    const auto r {static_cast<i32>(u)};
#elif CASE == 4
    const auto r {static_cast<std::int8_t>(u)};
#elif CASE == 5
    const auto r {static_cast<int>(u)};
#elif CASE == 6
    const auto r {static_cast<bounded_uint<0U, 200U>>(s)};
#elif CASE == 7
    const auto r {static_cast<bounded_int<-100, 100>>(u)};
#elif CASE == 8
    const auto r {static_cast<f64>(s)};
#elif CASE == 9
    const auto r {static_cast<unsigned long>(s)};
#elif CASE == 10
    const std::uint8_t r {u};
#elif CASE == 11
    const int r = s;
#elif CASE == 12
    const auto r {static_cast<bounded_float<0.0, 1.0>>(u)};
#endif
    static_cast<void>(r);
    std::puts("compiled");
    return 0;
}
