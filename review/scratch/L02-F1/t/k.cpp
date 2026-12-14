#include <boost/safe_numbers.hpp>
using namespace boost::safe_numbers;
int main() { constexpr auto r = u128 {-1}; (void)r; return 0; }
