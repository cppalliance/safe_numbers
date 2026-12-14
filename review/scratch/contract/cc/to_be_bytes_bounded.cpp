#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <format>
#include <algorithm>
#include <functional>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
bounded_uint<0U,10U> a{u8{1}}; auto r = to_be_bytes(a);
int main(){ return 0; }
