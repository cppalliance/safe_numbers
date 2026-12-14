#include <boost/safe_numbers/literals.hpp>
int main()
{
    using namespace boost::safe_numbers::literals;
    constexpr auto a {42_u8};
    constexpr auto e {340282366920938463463374607431768211455_u128};
    constexpr auto j {-170141183460469231731687303715884105727_i128};
    constexpr auto k {3.14_f32};
    constexpr auto f {-42_i8};
    return (a == 42_u8 && e > 1_u128 && j < 1_i128 && k > 1.0_f32 && f < 1_i8) ? 0 : 1;
}
