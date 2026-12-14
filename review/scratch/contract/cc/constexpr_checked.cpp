#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <format>
#include <algorithm>
#include <functional>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
constexpr auto x = checked_add(u8{255}, u8{1}); static_assert(!x.has_value());
int main(){ return 0; }
