#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <format>
#include <algorithm>
#include <functional>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
u8 a{1}; u16 b{1}; auto r = std::ref(a) + std::ref(b);
int main(){ return 0; }
