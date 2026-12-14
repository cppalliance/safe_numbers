#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <format>
#include <algorithm>
#include <functional>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
auto r = shr<overflow_policy::widen>(u8{1}, u8{1});
int main(){ return 0; }
