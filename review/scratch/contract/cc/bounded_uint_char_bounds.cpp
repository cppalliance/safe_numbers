#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <format>
#include <algorithm>
#include <functional>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
bounded_uint<u'a', u'z'> x {u16{100}};
int main(){ return 0; }
