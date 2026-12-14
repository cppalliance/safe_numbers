#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <format>
#include <algorithm>
#include <functional>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
bounded_float<-1.0f,1.0f> b{f32{0.5f}}; auto r = static_cast<f32>(b);
int main(){ return 0; }
