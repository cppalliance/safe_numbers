#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <format>
#include <algorithm>
#include <functional>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
constexpr sat_u8 x {sat_u8{255} + sat_u8{1}}; static_assert(x == sat_u8{255});
int main(){ return 0; }
