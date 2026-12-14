#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <format>
#include <algorithm>
#include <functional>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
bounded_uint<sat_u8{1}, sat_u8{9}> x {u8{5}};
int main(){ return 0; }
