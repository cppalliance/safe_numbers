#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <format>
#include <algorithm>
#include <functional>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
bounded_uint<0U,10U> a{u8{1}}; bounded_int<0,10> b{i8{1}}; auto r = a + b;
int main(){ return 0; }
