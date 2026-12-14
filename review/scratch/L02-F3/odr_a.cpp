#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/random.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <boost/safe_numbers/bounded_floats.hpp>
using namespace boost::safe_numbers;
u128 fa(u128 a, u128 b) { return a * b + a / b; }
i128 ga(i128 a, i128 b) { return a * b + a / b; }
