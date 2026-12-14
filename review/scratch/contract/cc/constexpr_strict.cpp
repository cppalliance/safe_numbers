#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <format>
#include <algorithm>
#include <functional>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
constexpr strict_u8 x {strict_u8{255} + strict_u8{1}};
int main(){ return 0; }
