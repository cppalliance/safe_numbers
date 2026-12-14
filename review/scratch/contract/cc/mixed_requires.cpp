#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <format>
#include <algorithm>
#include <functional>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
template <typename A, typename B> concept addable = requires(A a, B b) { a + b; }; static_assert(!addable<u8, u16>);
int main(){ return 0; }
