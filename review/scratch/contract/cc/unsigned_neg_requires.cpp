#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <format>
#include <algorithm>
#include <functional>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
template <typename A> concept negatable = requires(A a) { -a; }; static_assert(!negatable<u32>);
int main(){ return 0; }
