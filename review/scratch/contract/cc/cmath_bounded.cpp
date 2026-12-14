#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <format>
#include <algorithm>
#include <functional>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
bounded_float<0.0,4.0> a{f64{1.0}}; auto r = sqrt(a);
int main(){ return 0; }
