#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <format>
#include <algorithm>
#include <functional>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
auto h = std::hash<bounded_uint<0U,10U>>{}(bounded_uint<0U,10U>{u8{1}});
int main(){ return 0; }
