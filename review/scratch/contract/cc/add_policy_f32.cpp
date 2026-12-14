#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <format>
#include <algorithm>
#include <functional>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
auto r = add<overflow_policy::saturate>(f32{1.0f}, f32{1.0f});
int main(){ return 0; }
